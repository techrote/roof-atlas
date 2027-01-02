// Classic CYD board adapter. Pinout and touch calibration follow CYD-WANDERER
// b46048e, platform/esp32/board.hpp. Third-party credits in docs/notices.
#include "atlas.h"
#ifdef ATLAS_SECTOR
#include "sector_view.h"
namespace atlas {uint16_t* sectorScratch();}
#endif
#include "atlas_firmware_id.h"
#include "city_motion.h"
#include <esp_ota_ops.h>
#include "preview.h"
#include "textures.h"
#include "transfer.h"
#include "sampling/stream.h"
#include "sampling/temporal.h"
#include <Arduino.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <XPT2046_Touchscreen.h>
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <new>
#include <cstring>

SET_LOOP_TASK_STACK_SIZE(16384);

namespace {
constexpr int ClockHz = 40000000;
constexpr char firmware[]="atlas-fw:" ATLAS_FW_VERSION ":" ATLAS_FW_REVISION;
constexpr int DmaPixels = 320 * 8;
constexpr int BandPixels = 320 * 72; // largest Auto band, 24 rows expanded 3x
static_assert(BandPixels-atlas::App::DepthWords>=320*48);
static_assert(BandPixels-atlas::Temporal::Words>=DmaPixels);
static_assert(ATLAS_MODE >= 0 && ATLAS_MODE <= 2, "Invalid renderer");
constexpr auto identity = ATLAS_MODE == 0 ? "roof-atlas/stone" :
                          ATLAS_MODE == 1 ? "roof-atlas/neon" : "roof-atlas/hybrid";

class Display final : public lgfx::LGFX_Device {
  lgfx::Bus_SPI bus;
  lgfx::Panel_ILI9341_2 screen;
public:
  Display() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = ClockHz;
    b.freq_read = 4000000;
    b.spi_3wire = false;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = 14;
    b.pin_mosi = 13;
    b.pin_miso = 12;
    b.pin_dc = 2;
    bus.config(b);
    screen.setBus(&bus);
    auto s = screen.config();
    s.pin_cs = 15;
    s.pin_rst = -1;
    s.pin_busy = -1;
    s.invert = true;
    s.bus_shared = false;
    screen.config(s);
    setPanel(&screen);
  }
} lcd;
SPIClass touchBus(VSPI);
XPT2046_Touchscreen touch(33);
uint16_t* dma;
int dmaCapacity=DmaPixels,staged=0;
bool forcedSmall=false,usedBand=false;
int transfers=0,peak=0,lastTransfers=0,lastPeak=0;
uint32_t replyUs=0;
atlas::App* app;
atlas::RoofVisit visit;
bool ready, landscape = true, touchReady;
uint32_t lastUs, lastRenderUs, worstRenderUs, inputDrops, maxTouchGapUs, overflows;

// Two full payloads with monotonically ordered sequence numbers protected
// together with their data. World::load also validates the payload and spawn.
struct Record {
  uint32_t seq;
  uint8_t data[atlas::SaveSize];
  uint32_t checksum;

  uint32_t crc() const {
    const auto* bytes = reinterpret_cast<const uint8_t*>(this);
    uint32_t result = 0xffffffffu;
    for(size_t i=0; i<offsetof(Record, checksum); ++i) {
      result ^= bytes[i];
      for(int bit=0; bit<8; ++bit)
        result = (result >> 1) ^ ((result & 1) ? 0xedb88320u : 0u);
    }
    return ~result;
  }
};

class Journal {
  Preferences nvs;
  uint32_t revision=0, seq=0, changed=0, attempted=0;
  int active=1;
  uint8_t last[atlas::SaveSize]{};

  const char* key(int i) { return i ? "save-b" : "save-a"; }
  bool read(Preferences& store,int i,Record& r) {
    return store.getBytesLength(key(i)) == sizeof r &&
           store.getBytes(key(i), &r, sizeof r) == sizeof r && r.checksum == r.crc();
  }
public:
  uint32_t writes=0, errors=0, shipWrites=0;
  uint8_t persisted=0;
  uint32_t shipRetry=0;
  char shipKey[14]{};
  bool mounted=false, restored=false, pending=false;
  void begin(atlas::World& w) {
    mounted = nvs.begin("roof-atlas-v2", false);
    if (!mounted) { ++errors; return; }
    // A downgrade must still see both original 007 slots. An empty 008
    // namespace imports the latest valid old checkpoint read-only.
    Preferences old;
    const bool migrate=!nvs.isKey(key(0))&&!nvs.isKey(key(1))&&old.begin("roof-atlas-v1",true);
    Preferences& source=migrate?old:nvs;
    Record slots[2]{};
    bool ok[2]={read(source,0,slots[0]),read(source,1,slots[1])};
    int first = ok[1] && (!ok[0] || int32_t(slots[1].seq-slots[0].seq)>0) ? 1 : 0;
    for(int n=0; n<2; ++n) {
      int i = first ^ n;
      if (ok[i] && w.load(slots[i].data)) {
        active=i;
        seq=slots[i].seq;
        restored=true;
        break;
      }
      if(source.getBytesLength(key(i))) ++errors;
    }
    if(migrate)old.end();
    // Store the monotone watch settings separately from both journal
    // records. No write when boarding or leaving the district.
    snprintf(shipKey,sizeof shipKey,"sc1-%08x",unsigned(w.seed));
    persisted=nvs.getUChar(shipKey,0);
    if(persisted>7){++errors;persisted=0;}
    w.systems=persisted;
    revision=w.revision;
    w.save(last);
    attempted=millis()-5000u;
  }
  void service(const atlas::World& w) {
    if (!mounted) return;
    uint32_t now=millis();
    if(w.systems!=persisted && (!shipRetry || now-shipRetry>=5000)){
      if(nvs.putUChar(shipKey,w.systems)==1 && nvs.getUChar(shipKey,255)==w.systems){
        persisted=w.systems;++shipWrites;shipRetry=0;
      }else{++errors;shipRetry=now;}
    }
    if (revision != w.revision) {
      revision=w.revision;
      changed=now;
      pending=true;
    }
    if (!pending || w.climbing || now-changed<2000 || now-attempted<5000) return;
    Record data{};
    w.save(data.data);
    if (std::memcmp(last, data.data, sizeof last)==0) { pending=false; return; }
    commit(data,now);
  }
  uint32_t sequence() const { return seq; }
  uint32_t checkpointId() const {
    uint32_t id;
    std::memcpy(&id,last+atlas::SaveSize-sizeof id,sizeof id);
    return id;
  }
  // Re-save the existing payload into the other journal slot. Refuse to
  // replace a live checkpoint or use a stale or unverified source record.
  bool duplicate(const atlas::World& w) {
    if(!mounted || !restored || pending || w.revision!=revision || w.city || w.climbing) return false;
    Record data{}, prior{};
    w.save(data.data);
    if (std::memcmp(data.data,last,sizeof last) || !read(nvs,active,prior) ||
        prior.seq!=seq || std::memcmp(prior.data,last,sizeof last)) return false;
    return commit(data,millis());
  }
private:
  bool commit(Record& data,uint32_t now) {
    Record copy{};
    data.seq=seq+1;
    data.checksum=data.crc();
    const int dst=active^1;
    attempted=now;
    if (nvs.putBytes(key(dst), &data, sizeof data)!=sizeof data ||
        !read(nvs,dst,copy) || std::memcmp(&data, &copy, sizeof data)!=0) {
      ++errors;
      return false;
    }
    std::memcpy(last, data.data, sizeof last);
    active=dst;
    seq=data.seq;
    pending=false;
    ++writes;
    return true;
  }
} journal;

// Keep rendering immutable while the independent VSPI bus samples touch.
// Adjacent moves may coalesce, never a queued press/release pair.
struct Contact { int16_t x,y; bool down; uint32_t atUs; };
Contact events[32]{}, last{};
int count;
bool fenced;
uint32_t lastRead;
uint32_t oldestSample, inputAge[256], batches;
uint32_t profileGap;
uint32_t age95() {
  uint32_t rank=batches-batches/20u;
  for(int i=0;i<255;++i) {
    if(rank<=inputAge[i]) return (i+1)*2;
    rank-=inputAge[i];
  }
  return 0; // at least 510 ms, beyond histogram range
}
int scale(int v, int size) { return constrain(v-200,0,3700)*(size-1)/3700; }

// Only the loop core owns SPI. The next frame may project into
// disjoint scratch during the final transfer. Retire on the first
// observation of SPI idle, or fence before ownership changes.
struct PanelTail {
  bool active=false,measured=false;
  uint32_t sample=0;
  uint32_t* completion=nullptr;
  void close(){
    if(!active)return;
    lcd.waitDMA();
    lcd.endWrite();
    const uint32_t done=micros();
    if(completion)*completion=done;
    if(measured){
      const uint32_t bin=(done-sample)/2000;
      ++inputAge[bin>255?255:bin];
      ++batches;
    }
    active=false;
    completion=nullptr;
  }
  void poll(){if(active&&!lcd.dmaBusy())close();}
} tail;
bool panelStarted=false,splitTransfer=false;
// Blackwater uses only its own strip memory. Alternate two banks in
// the existing 72-row DMA block so the next strip can be packed while
// the panel reads the previous one. Half filters can carry one row pair.
constexpr int CaveBank=BandPixels/2;
static_assert(CaveBank>=320*(2*16+2));
bool caveBanks=false;
int wireBase=0;
void IRAM_ATTR acquire() {
  tail.poll();
  const uint32_t now=micros(), elapsed=now-lastRead;
  if (!touchReady || elapsed<4500) return;
  if (elapsed>maxTouchGapUs) maxTouchGapUs=elapsed;
  if (elapsed>profileGap) profileGap=elapsed;
  lastRead=now;
  Contact point=last;
  point.atUs=now;
  point.down=touch.touched();
  if (point.down) {
    TS_Point p=touch.getPoint();
    if (p.z<0 || p.x<0 || p.y<0 || p.x>4095 || p.y>4095) return;
    int x=scale(p.y,320), y=scale(4100-p.x,240);
    point.x=landscape?x:y;
    point.y=landscape?y:319-x;
  } else if (!last.down) return;
  last=point;
  if (count>=3 && events[count-1].down && events[count-2].down &&
      events[count-3].down && point.down && now-events[count-2].atUs<16000u) {
    events[count-1]=point;
    return;
  }
  if (count==32) { inputDrops+=count; count=0; fenced=true; }
  if (!count) oldestSample=now;
  events[count++]=point;
}

void fence() {
  app->stop();
  count=0;
  fenced=last.down;
}
void dispatch() {
  if (fenced) {
    app->stop();
    if (!last.down) fenced=false;
  } else {
    for(int i=0; i<count; ++i) {
      app->sample(lastUs,events[i].atUs,events[i].down,events[i].x,events[i].y);
      if (app->landscape!=landscape) { fence(); break; }
    }
  }
  count=0;
}

atlas::Temporal history;
const atlas::NativeTables* tables=nullptr;
const atlas::botany::Raster* weaveTiles=nullptr;
bool selectBuffer(bool small) {
  tail.close();
  const auto caps=MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL;
  if (dma && forcedSmall==small && (small || dmaCapacity==BandPixels)) return true;
  history.release();
  atlas::releaseFittings();
  uint16_t* next=nullptr;
  int capacity=BandPixels;
  if (!small) next=static_cast<uint16_t*>(heap_caps_malloc(BandPixels*2,caps));
  if (!next) {
    capacity=DmaPixels;
    if (dma && dmaCapacity==capacity) { forcedSmall=small; return true; }
    next=static_cast<uint16_t*>(heap_caps_malloc(DmaPixels*2,caps));
  }
  if (!next) return false;
  // Called at boot or between frames after the previous DMA has drained.
  tables=nullptr;weaveTiles=nullptr;
  if (dma) heap_caps_free(dma);
  dma=next;dmaCapacity=capacity;forcedSmall=small;
  return true;
}
// Finish the transfer before the first write into its source buffer. While
// that transfer runs, the renderer uses only its separate RGB/depth strips.
// Optional panel-word checks for deterministic motion replays. This runs
// before DMA takes ownership, including the final short band and HUD.
// Proof runs carry an extra per-pixel cost and are separate from timings.
uint32_t* panelCheck=nullptr;
void sendBand() {
  if (!staged) return;
  const auto* pixels=dma+wireBase;
  if(panelCheck){
    uint32_t code=*panelCheck;
    for(int i=0;i<staged;++i)code=(code^pixels[i])*16777619u;
    *panelCheck=code;
  }
  ++transfers;
  if (peak<staged) peak=staged;
  if(splitTransfer||caveBanks){
    const auto now=micros();
    lcd.waitDMA();
    app->timing.wireWait+=micros()-now;
  }
  lcd.writePixelsDMA(reinterpret_cast<const lgfx::swap565_t*>(pixels),staged);
  staged=0;
  if(caveBanks)wireBase=CaveBank-wireBase;
}
void beginStrip(int n) {
  acquire();
  if(!panelStarted){
    tail.close();
    lcd.startWrite();
    lcd.setAddrWindow(0,0,app->width(),app->height());
    panelStarted=true;
  }
  // The tail has a single owner per frame. With history present the
  // first 12 landscape rows (16 portrait) still hold a complete strip.
  const int reserved=history.usingTail()?atlas::Temporal::Words:
                     app->bandDepth?atlas::App::DepthWords:0;
  const int extra=app->nativeTables?atlas::App::TableWords:app->weavePlants?atlas::App::PlantWords:0;
  const int limit=caveBanks?CaveBank:dmaCapacity-reserved-extra;
  if (staged+n>limit) sendBand();
  if (!staged && !splitTransfer && !caveBanks) {
    const uint32_t now=micros();
    lcd.waitDMA();
    app->timing.wireWait+=micros()-now;
  }
}
atlas::HalfStream halfStream;
uint8_t activeSampling=0;
uint32_t sampleFallbacks=0;
void endStrip(int n) {
  staged+=n;
  if (!app->flushBand && (!activeSampling||staged>=8*app->width())) sendBand();
}
void strip(void*,int,int,const uint16_t*);
void scaledStrip(void*,int y,int rows,const uint16_t* src,int div) {
  if(activeSampling&&div==2){
    const int w=app->width(),h=app->height();
    if(activeSampling==2&&(app->perfMask&16)&&!((y|rows)&1)){
      // Preserve the touch-service cadence and both DMA buffer capacities.
      for(int py=y;py<y+rows;py+=2,src+=w/2){
        // Optionally stage a six-row prefix while the previous suffix
        // transfers. The two regions and the depth tail are disjoint.
        // The suffix occupies rows [0,34), the next six-row prefix
        // [34,40). Neither ever needs to touch the plant table.
        static_assert(BandPixels-atlas::App::DepthWords-atlas::App::PlantWords==40*320);
        const int row=splitTransfer?py%40:40;
        if(splitTransfer)wireBase=row<6?34*320:0;
        beginStrip(2*w);
        auto* dst=dma+wireBase+staged;
        atlas::weaveWire(dst,src,w/2);
        if(py+2>h-29)app->overlay(py,2,dst,true);
        endStrip(2*w);
        if(row==4)sendBand();
      }
      return;
    }
    halfStream.push(y,rows,src,w,h,activeSampling,app->samplePhase,
      [w,h](int py,uint16_t* pair,const uint16_t* row){
        if(activeSampling==4){
          history.resolve(pair,row,py);
          history.resolve(pair+w,row,py+1);
        }
        if(py+2>h-29)app->overlay(py,2,pair);
        strip(nullptr,py,2,pair);
      });
    return;
  }
  const int width=app->width(),n=width*rows;
  beginStrip(n);
  if(app->scaledPrompt){
    atlas::directWire(dma+wireBase+staged,width,y,rows,src,div);
    if(y+rows>app->height()-29)app->overlay(y,rows,dma+wireBase+staged,true);
  }else atlas::expandWire(dma+wireBase+staged,width,y,rows,src,div);
  endStrip(n);
}
void strip(void*, int, int rows, const uint16_t* p) {
  const int n=app->width()*rows; // sink contract, at most eight rows
  beginStrip(n);
  // The source strip and both DMA buffers are word aligned. Swap both
  // pixels together without reversing their order or aliasing uint16_t.
  auto* const target=dma+wireBase+staged;
  if(!((uintptr_t(p)|uintptr_t(target))&3u) && !(n&1)){
    auto* dst=static_cast<uint16_t*>(__builtin_assume_aligned(target,4));
    auto* src=static_cast<const uint16_t*>(__builtin_assume_aligned(p,4));
    for(int i=0;i<n;i+=2){
      uint32_t pair;
      std::memcpy(&pair,src+i,4);
      pair=((pair&0x00ff00ffu)<<8)|((pair>>8)&0x00ff00ffu);
      std::memcpy(dst+i,&pair,4);
    }
  }else for(int i=0;i<n;++i)target[i]=__builtin_bswap16(p[i]);
  endStrip(n);
}
bool IRAM_ATTR sampleDuringDraw() {
  acquire();
  return count && !fenced;
}
bool IRAM_ATTR sampleOnly() { acquire(); return false; }
void present(bool allowYield=false,uint32_t* done=nullptr,bool measure=false,uint32_t sample=0) {
  const uint32_t start=micros();
  transfers=peak=0;
  const uint32_t frames=app->stats.frames;
  app->service=allowYield?sampleDuringDraw:sampleOnly;
  app->submitScaled=scaledStrip;
  const bool garden=app->handheld&&app->world.wing==1&&app->faceMode>=15;
  const bool cave=app->world.wing==4;
  const bool simpleDeck=cave||app->world.wing>=5;
  activeSampling=(garden||simpleDeck)&&app->divisor()==2&&!app->menu&&!app->map&&!app->journal?app->sampling:0;
  if(simpleDeck&&(activeSampling==3||activeSampling==4||activeSampling==7))activeSampling=2;
  // Pulse on the simulation clock. Menus and paused scenes do not
  // advance the pattern. Only Ripple uses the tagged visible surfaces.
  app->ripple=activeSampling==7?&halfStream.wet:nullptr;
  app->samplePhase=activeSampling>=6&&app->fx&&app->animation?uint8_t(app->artTime/6):0;
  // Only the ordinary landscape Weave schedule has six 40-row
  // bands, no history and a disjoint 16-row depth allocation.
  const bool weave=garden&&activeSampling==2&&app->landscape&&dmaCapacity==BandPixels&&
                   (app->perfMask&16)&&!(app->tuning&16)&&app->world.city;
  const bool ship=app->world.wing>=5&&app->handheld&&app->faceMode>=15;
  const bool native=(garden||ship)&&app->landscape&&app->world.city&&dmaCapacity==BandPixels&&
                    app->divisor()==1&&!app->menu&&!app->map&&!app->journal;
  const bool caveBand=cave&&app->handheld&&app->world.city&&app->landscape&&
                      !app->menu&&!app->map&&!app->journal&&dmaCapacity==BandPixels&&app->divisor()<=2;
  const bool overlap=(weave||native||caveBand)&&app->overlapLCD;
  splitTransfer=weave&&app->splitLCD;
  // A change of layout may repurpose the previous bank for garden tables.
  // Otherwise beginStrip retires the tail before writing any new pixels.
  const bool alternate=caveBand&&app->splitLCD;
  if(!overlap||alternate!=caveBanks)tail.close();
  caveBanks=alternate;
  wireBase=0;
  panelStarted=false;
  if(activeSampling==4){
    auto* tail=dmaCapacity>=BandPixels?dma+dmaCapacity-atlas::Temporal::Words:nullptr;
    if(history.reserve(tail))app->samplePhase=history.begin(app->world,app->landscape);
    else {activeSampling=3;++sampleFallbacks;}
  }else history.release();
  app->scaledPrompt=app->faceMode>=10;
  app->flushBand=app->handheld && app->world.city && !app->menu && !app->map &&
                 !app->journal && dmaCapacity>=BandPixels ? sendBand : nullptr;
  if (landscape!=app->landscape) {
    landscape=app->landscape;
    lcd.setRotation(landscape?5:4);
  }
  app->bandDepth=app->flushBand&&(garden||native)&&app->landscape&&!history.usingTail()
                 ?dma+dmaCapacity-atlas::App::DepthWords:nullptr;
  // Native sends at most 16 full-width rows per transfer. Reserve the
  // unused middle of the band allocation only in that layout. The old
  // transfer might be a full Weave band on a resolution change.
  static_assert(BandPixels==16*320+atlas::App::TableWords+atlas::App::DepthWords);
  if(native&&app->tableCache&&app->bandDepth){
    if(!tables){
      tail.close();
      tables=atlas::prepareNativeTables(app->bandDepth-atlas::App::TableWords);
    }
    app->nativeTables=tables;
  }else tables=nullptr;
  if(weave&&app->tableCache&&app->bandDepth){
    if(!weaveTiles){
      tail.close();
      weaveTiles=atlas::prepareWeavePlants(app->bandDepth-atlas::App::PlantWords);
    }
    app->weavePlants=weaveTiles;
  }else weaveTiles=nullptr;
  app->render(strip,nullptr);
  app->nativeTables=nullptr;app->weavePlants=nullptr;
  app->bandDepth=nullptr;app->ripple=nullptr;
  const uint32_t finish=micros();
  sendBand();
  if(panelStarted){
    tail.active=true;
    tail.completion=done;
    tail.sample=sample;
    tail.measured=measure;
  }
  if(!overlap||app->stats.frames==frames)tail.close();
  if (app->stats.frames==frames) return; // interrupted idle refresh
  usedBand=app->flushBand!=nullptr;
  lastTransfers=transfers;
  lastPeak=peak;
  app->timing.wireDrain=micros()-finish;
  app->timing.submit+=app->timing.wireDrain;
  lastRenderUs=micros()-start;
  if (lastRenderUs>worstRenderUs) worstRenderUs=lastRenderUs;
  overflows+=app->stats.overflow;
}

// Capture the reference route without altering the player's state or save.
// Each route uses fixed ticks. No serial writes while timing.
struct Benchmark {
  atlas::App* player=nullptr;
  uint32_t time[70]{}, worst=0;
  int frame=0;
  uint32_t drops=0, overflow=0;
  int probe=-1;
  bool rates=false,proof=false;
  uint32_t checks[24]{};
  // Includes the warmup completion. Report completed SPI intervals as
  // well as CPU times. Charge the final tail even on a short capture.
  uint32_t done[25]{},wallStart=0,wallUs=0;
  static constexpr int StrideFrames=240;
  uint32_t* stride=nullptr;
  uint32_t wrongMode=0;
  char tiers[25]{},samples[25]{};
  uint32_t fallbacks=0;
  struct Part {
    atlas::HandheldTiming total;
    uint32_t gap;
    int divisor,assisted,staged,replays,peakFacets;
    void record(const atlas::App& a) {
      const auto& t=a.timing;
      total.setup+=t.setup; total.faces+=t.faces; total.sky+=t.sky;
      total.lines+=t.lines; total.glow+=t.glow; total.submit+=t.submit;
      total.visibility+=t.visibility;total.shade+=t.shade;total.arches+=t.arches;
      total.firstHull+=t.firstHull;total.rig+=t.rig;total.mainRig+=t.mainRig;
      total.join+=t.join;total.merge+=t.merge;
      total.wireWait+=t.wireWait;total.wireDrain+=t.wireDrain;
      total.copyUs+=t.copyUs;total.hullUs+=t.hullUs;total.hullWait+=t.hullWait;
      total.rowWait+=t.rowWait;total.earlyUs+=t.earlyUs;total.pairs+=t.pairs;
      gap=profileGap;assisted+=a.assisted;staged+=a.stagedHull;replays+=a.replayed;
      if(peakFacets<a.cachedFacets)peakFacets=a.cachedFacets;
      if (!divisor) divisor=a.stats.divisor;
      else if (divisor!=a.stats.divisor) divisor=-1;
    }
    void report() const {
      Serial.printf("{\"div\":%d,\"worker_frames\":%d,\"prefetch_frames\":%d,\"replay_frames\":%d,\"peak_cached\":%d,\"gap_us\":%u,\"timing_us\":[%u,%u,%u,%u,%u,%u],\"face_us\":[%u,%u,%u],\"first_us\":[%u,%u,%u,%u,%u],\"dma_us\":[%u,%u],\"schedule\":[%u,%u,%u,%u,%u,%u]}",
                    divisor,assisted,staged,replays,peakFacets,gap,total.setup,total.faces,total.sky,total.lines,total.glow,total.submit,
                    total.visibility,total.shade,total.arches,
                    total.firstHull,total.rig,total.mainRig,total.join,total.merge,total.wireWait,total.wireDrain,
                    total.copyUs,total.hullUs,total.hullWait,total.rowWait,total.earlyUs,total.pairs);
    }
  } parts[2]{};
  uint32_t lowHeap=0;
  void start(atlas::MotionOptions options={}) {
    history.release();
    fallbacks=sampleFallbacks;
    atlas::releaseFittings();
    auto* test=new(std::nothrow) atlas::App;
    if (!test) { Serial.println("ERR memory"); return; }
    probe=options.route;rates=options.rates;proof=options.proof;
    if (probe>=0) {
      test->init(atlas::Hybrid);
      test->pack=1;
      test->landscape=app->landscape;
      test->fx=app->fx;test->fxMask=app->fxMask;
      test->handheld=(probe&1)!=0;
      if (options.mode>=0) test->faceMode=uint8_t(options.mode);
      test->perfMask=options.perfMask;test->tuning=options.tuning;test->pipeline(options.pipeline);
      test->sampling=options.sampling;test->flora=app->flora;
      test->adaptiveTurns=options.adaptive;
      test->quality=options.quality;
      if (!atlas::motionStart(*test,probe/2)) {
        delete test;
        Serial.println("ERR route");
        return;
      }
      if(options.stride){
        stride=new(std::nothrow) uint32_t[StrideFrames+1]{};
        if(!stride){delete test;Serial.println("ERR memory");return;}
        wrongMode=0;
      }
      parts[0]=parts[1]=Part{};
      lowHeap=UINT32_MAX;
    } else {
      test->init(app->style, app->world.seed);
      test->quality=app->quality;
      test->pack=app->pack;
      test->landscape=app->landscape;
      if (app->world.area) test->world.jump(app->world.area);
    }
    fence();
    test->world.geometry=app->world.geometry+1;
    player=app;
    app=test;
    drops=inputDrops;
    overflow=0;
    frame=probe>=0?-1:0;
    worst=0;
    Serial.println("BENCH START");
    Serial.flush();
  }
  void end(bool complete) {
    if (!player) return;
    tail.close();
    if(complete&&stride){
      const auto& w=app->world;
      Serial.printf("{\"type\":\"motion\",\"route\":%d,\"stride\":true,\"frames\":%d,\"ticks\":%u,"
                    "\"revision\":\"%s\",\"pipeline\":%u,\"dma_pixels\":%d,\"quality\":%u,\"sampling\":%u,"
                    "\"flora\":%u,\"wrong_mode\":%u,\"contacts\":%u,\"dropped\":%u,\"input_drops\":%u,"
                    "\"overflows\":%u,\"fallbacks\":%u,\"min_heap\":%u,\"end\":[%d,%d,%d,%d],\"parts\":[",
                    probe/2,StrideFrames,w.tick,ATLAS_FW_REVISION,app->pipeline(),dmaCapacity,unsigned(app->quality),
                    unsigned(app->sampling),unsigned(app->flora),wrongMode,unsigned(w.contacts),app->stats.dropped,
                    inputDrops-drops,overflow,sampleFallbacks-fallbacks,lowHeap,int(w.x*100),int(w.feet*100),int(w.z*100),int(w.yaw*100));
      parts[0].report();
      Serial.printf("],\"wall_us\":%u,\"period_us\":[",wallUs);
      for(int i=0;i<StrideFrames;++i)Serial.printf("%s%u",i?",":"",stride[i+1]-stride[i]);
      Serial.println("]}");
    }else if (complete && probe>=0) {
      const auto& w=app->world;
      Serial.printf("{\"type\":\"motion\",\"route\":%d,\"fast\":%d,\"frames\":24,\"ticks\":%u,"
                    "\"revision\":\"%s\",\"face_mode\":%d,\"perf\":%u,\"tuning\":%u,\"dma_path\":\"%s\",\"dma_pixels\":%d,"
                    "\"contacts\":%u,\"dropped\":%u,\"input_drops\":%u,\"overflows\":%u,"
                    "\"min_heap\":%u,\"end\":[%d,%d,%d,%d],\"parts\":[",
                    probe/2,probe&1,w.tick,ATLAS_FW_REVISION,int(app->faceMode),unsigned(app->perfMask),unsigned(app->tuning),usedBand?"band":"strip",
                    dmaCapacity,unsigned(w.contacts),app->stats.dropped,
                    inputDrops-drops,overflow,lowHeap,int(w.x*100),int(w.feet*100),int(w.z*100),int(w.yaw*100));
      parts[0].report();
      Serial.print(',');
      parts[1].report();
      Serial.printf("],\"tiers\":\"%s\",\"rates\":%d,\"sampling\":%u,\"flora\":%u,\"samples\":\"%s\",\"fallbacks\":%u,\"render_us\":[",tiers,int(rates),unsigned(app->sampling),unsigned(app->flora),samples,sampleFallbacks-fallbacks);
      for(int i=0;i<24;++i) Serial.printf("%s%u",i?",":"",time[i]);
      Serial.printf("],\"pipeline\":%u,\"wall_us\":%u,\"period_us\":[",app->pipeline(),wallUs);
      for(int i=0;i<24;++i) Serial.printf("%s%u",i?",":"",done[i+1]-done[i]);
      if(proof){
        Serial.print("],\"panel_fnv32\":[");
        for(int i=0;i<24;++i)Serial.printf("%s%u",i?",":"",checks[i]);
      }
      Serial.println("]}");
    } else if (complete) {
      uint32_t sum=0;
      for (auto t:time) sum+=t;
      Serial.printf("{\"type\":\"benchmark\",\"edition\":10,\"pack\":%u,\"seed\":%u,\"overflows\":%u,"
                    "\"frames\":70,\"area\":%u,\"style\":%u,\"quality\":%u,"
                    "\"width\":%d,\"total_us\":%u,\"worst_us\":%u,\"input_drops\":%u,\"render_us\":[",
                    unsigned(app->pack),app->world.seed,overflow,unsigned(app->world.area),unsigned(app->style),unsigned(player->quality),
                    app->width(),sum,worst,inputDrops-drops);
      for(int i=0;i<70;++i) Serial.printf("%s%u",i?",":"",time[i]);
      Serial.println("]}");
    } else Serial.println("BENCH CANCELLED");
    delete[] stride;stride=nullptr;
    player->world.geometry=app->world.geometry+1;
    history.release();
    delete app;
    app=player;
    player=nullptr;
    fence();
    lastUs=micros();
  }
  void run() {
    if (probe>=0) {
      if (frame<0) {
        present(false,stride?stride:done); // Prime the pipeline, including the first transfer.
        wallStart=micros();
        ++frame;
        return;
      }
      if(stride){
        if(!frame)profileGap=0;
        atlas::strideFrame(*app,frame);
        present(false,stride+frame+1);
        if(++frame==StrideFrames){tail.close();wallUs=micros()-wallStart;}
        wrongMode+=app->stats.divisor!=(app->quality==atlas::Native?1:2)||activeSampling!=app->sampling;
        overflow+=app->stats.overflow;
        parts[0].record(*app);
        const uint32_t heap=ESP.getFreeHeap();
        if(heap<lowHeap)lowHeap=heap;
        if(last.down||count||!digitalRead(0))end(false);
        else if(frame==StrideFrames)end(true);
        return;
      }
      if (!(frame%12)) profileGap=0;
      if(rates)atlas::turnSample(*app,frame);
      else atlas::motionFrame(*app,probe/2,frame);
      if(proof){checks[frame]=2166136261u;panelCheck=&checks[frame];}
      present(false,done+frame+1);
      if(frame==23){
        tail.close();
        wallUs=micros()-wallStart;
      }
      panelCheck=nullptr;
      overflow+=app->stats.overflow;
      samples[frame]=char('0'+activeSampling);
      tiers[frame]=char('0'+app->stats.divisor);
      parts[frame/12].record(*app);
      const uint32_t heap=ESP.getFreeHeap();
      if (heap<lowHeap) lowHeap=heap;
      time[frame++]=lastRenderUs;
      if (last.down || count || !digitalRead(0)) end(false);
      else if (frame==24) end(true);
      return;
    }
    atlas::Input input;
    if (frame>=8 && frame<22) input.drive=1;
    else if (frame>=22 && frame<31) input.turn=.72f;
    else if (frame>=40 && frame<52) input.drive=-.82f;
    else if (frame>=52 && frame<60) input.turn=-.72f;
    for (int i=0;i<6;++i) app->world.step(input);
    app->artTime+=6;
    if (player->quality==atlas::Auto) {
      if (input.turn) app->quality=atlas::Third;
      else if (input.drive || frame==31 || frame==60) app->quality=atlas::Half;
      else app->quality=atlas::Native;
    }
    present();
    overflow+=app->stats.overflow;
    time[frame++]=lastRenderUs;
    if(lastRenderUs>worst) worst=lastRenderUs;
    if (last.down || count || !digitalRead(0)) end(false);
    else if (frame==70) end(true);
  }
} bench;
#ifdef ATLAS_SECTOR
#include "sector_panel.inc"
#endif

void status() {
  const uint32_t start=micros();
  auto& w=app->world;
  auto& s=app->stats;
  const auto* slot=esp_ota_get_running_partition();
  Serial.printf("{\"type\":\"status\",\"build\":\"%s\",\"edition\":10,\"pack\":%u,\"seed\":%u,\"overlay\":%d,"
                "\"firmware\":\"%s\",\"revision\":\"%s\",\"dma_path\":\"%s\",\"dma_policy\":\"%s\","
                "\"dma_transfers\":%d,\"dma_peak_pixels\":%d,\"face_mode\":%d,\"perf\":%u,\"tuning\":%u,"
                "\"pipeline\":%u,\"handheld\":%d,\"worker\":%d,\"worker_margin\":%u,\"idle_yields\":%u,\"dma_pixels\":%d,\"previous_reply_us\":%u,"
                "\"city\":%d,\"pumps\":%d,\"logs\":%u,\"level\":%d,"
                "\"x100\":%d,\"z100\":%d,\"yaw100\":%d,\"feet100\":%d,\"climbing\":%d,"
                "\"preview\":%d,\"roof\":%d,\"can_conduct\":%d,\"largest_8bit\":%u,"
                "\"moons\":%d,\"aligned\":%d,\"area\":%u,\"style\":%u,\"quality\":%u,"
                "\"divisor\":%d,\"width\":%d,\"tick\":%u,\"frames\":%u,\"render_us\":%u,"
                "\"worst_us\":%u,\"steps_dropped\":%u,\"input_drops\":%u,\"touch_gap_us\":%u,"
                "\"touch_ready\":%d,\"segments\":%u,\"faces\":%u,\"overflows\":%u,"
                "\"free_heap\":%u,\"min_heap\":%u,\"largest_dma\":%u,\"stack_margin\":%u,"
                "\"workspace\":%u,\"nvs\":%d,\"restored\":%d,\"pending\":%d,"
                "\"wing\":%d,\"systems\":%d,\"ship_saved\":%d,\"ship_writes\":%u,"
                "\"fx\":%d,\"mask\":%d,\"sampling\":%u,\"flora\":%u,\"sample_active\":%u,\"fallbacks\":%u,\"app_offset\":%u,\"slot\":\"%s\","
                "\"save_seq\":%u,\"checkpoint\":\"%08x\","
                "\"writes\":%u,\"save_errors\":%u,\"batches\":%u,\"input_p95_ms\":%u}\n",
                identity,unsigned(app->pack),w.seed,app->menu||app->map||app->journal,
                ATLAS_FW_VERSION,firmware+sizeof("atlas-fw:" ATLAS_FW_VERSION ":")-1,
                usedBand?"band":"strip",forcedSmall?"forced-small":dmaCapacity==BandPixels?"auto":"fallback",
                lastTransfers,lastPeak,int(app->faceMode),unsigned(app->perfMask),unsigned(app->tuning),
                app->pipeline(),app->handheld,app->assisted,atlas::workerMargin(),app->idleYields,dmaCapacity,replyUs,
                w.city,w.cityPower,unsigned(w.cityNotes),int(w.feet),
                int(w.x*100),int(w.z*100),int(w.yaw*100),int(w.feet*100),w.climbing,
                visit.stage,!w.city&&w.feet==9,w.nearby()==atlas::Conduct&&w.harmonies()==atlas::Areas,
                heap_caps_get_largest_free_block(MALLOC_CAP_8BIT|MALLOC_CAP_INTERNAL),w.harmonies(),w.finale,
                unsigned(w.area),unsigned(app->style),unsigned(app->quality),
                s.divisor,app->width(),w.tick,s.frames,lastRenderUs,worstRenderUs,s.dropped,
                inputDrops,maxTouchGapUs,touchReady,s.segments,s.faces,overflows,
                ESP.getFreeHeap(),ESP.getMinFreeHeap(),heap_caps_get_largest_free_block(MALLOC_CAP_DMA),
                unsigned(uxTaskGetStackHighWaterMark(nullptr)),unsigned(atlas::rendererBytes()),
                journal.mounted,journal.restored,journal.pending,
                int(w.wing),int(w.systems),int(journal.persisted),journal.shipWrites,
                int(app->fx),int(app->fxMask),unsigned(app->sampling),unsigned(app->flora),unsigned(activeSampling),sampleFallbacks,unsigned(slot?slot->address:0),slot?slot->label:"unknown",
                journal.sequence(),journal.checkpointId(),
                journal.writes,journal.errors,
                batches,batches?age95():0u);
  replyUs=micros()-start;
}

void command(const char* cmd) {
  tail.close();
  if (!strcmp(cmd,"cancel")) { bench.end(false); return; }
  if (bench.player) return;
  if (!strcmp(cmd,"status")) { status(); return; }
#ifdef ATLAS_SECTOR
  if(!strcmp(cmd,"local-status")){local.report();return;}
  if(local.active){
    if(!strcmp(cmd,"local-exit")){local.leave();Serial.println("OK");}
    else if(!strcmp(cmd,"local-gloom")){local.mode^=16;Serial.println("OK");}
    else if(!strcmp(cmd,"local-props")){local.mode^=8;Serial.println("OK");}
    else if(std::strlen(cmd)==11&&!std::strncmp(cmd,"local-opt ",10)&&cmd[10]>='0'&&cmd[10]<='7'){
      local.mode=(local.mode&24)|unsigned(cmd[10]-'0');Serial.println("OK");
    }else if(std::strlen(cmd)==14&&!std::strncmp(cmd,"local-motion ",13)&&cmd[13]>='0'&&cmd[13]<='7'&&!last.down&&!count){
      local.compare((local.mode&24)|unsigned(cmd[13]-'0'));
    }else Serial.println("ERR leave local map");
    return;
  }
  if(!strcmp(cmd,"local-map")){
    if(visit.player||journal.pending||app->world.climbing||app->held||last.down||count){
      Serial.println("ERR finish interaction");return;
    }
    local.enter();Serial.println("OK");return;
  }
#endif
  if (!strcmp(cmd,"arith")) {
    Serial.println(atlas::checkProjectionMath()?"OK":"ERR projection mismatch");
    return;
  }
  if (!strcmp(cmd,"dma small") || !strcmp(cmd,"dma auto") || !strcmp(cmd,"save-copy")) {
    if (visit.player || journal.pending || app->world.climbing || app->held || last.down ||
        count || app->menu || app->journal || app->map || app->paused || staged) {
      Serial.println("ERR finish interaction");return;
    }
    if (cmd[0]=='s') {
      Serial.println(journal.duplicate(app->world)?"OK":"ERR checkpoint mismatch");
    } else {
      Serial.println(selectBuffer(cmd[4]=='s')?"OK":"ERR memory");
    }
    return;
  }
  if (!strcmp(cmd,"bench")) {
    if(visit.player||app->world.city)Serial.println("ERR exit preview first");
    else bench.start();
    return;
  }
  const size_t n=std::strlen(cmd);
  const int arg=n?cmd[n-1]-'0':-1;
  atlas::MotionOptions options;
  if (options.parse(cmd)) {
    if (visit.player || journal.pending || app->world.climbing || app->held ||
        last.down || count || app->menu || app->journal || app->map || app->paused)
      Serial.println("ERR finish interaction");
    else bench.start(options);
    return;
  }
  if (!strcmp(cmd,"wheel") || !strcmp(cmd,"pool")) {
    // Park for touch testing without operating the valve or writing a save.
    auto& w=app->world;
    const bool pool=cmd[0]=='p';
    // Recreate the slow pool view seen on the first small-buffer walk.
    const float x=pool?14.71f:15.5f,y=pool?5.f:1.f,z=pool?15.77f:23.2f;
    if(w.wing!=1||journal.pending||w.climbing||app->held||last.down||count||
       app->menu||app->map||app->journal||app->paused||!w.stand(x,y,z)){
      Serial.println("ERR start on Grow Ladder");return;
    }
    fence();w.x=x;w.feet=y;w.z=z;w.speed=0;
    w.yaw=pool?.27f:0;w.pitch=pool?.12f:0;w.checkpoint();
    app->idle=0;lastUs=micros();
  } else if (n==7&&!strncmp(cmd,"field ",6)&&arg>=7&&arg<=9) {
    if(visit.player||journal.pending||app->held||!app->world.visitField(arg)){
      Serial.println("ERR finish interaction");return;
    }
    fence();app->idle=0;app->menu=app->map=app->journal=app->paused=false;lastUs=micros();
  } else if (!strcmp(cmd,"cave")||!strcmp(cmd,"derelict")) {
    if(visit.player||journal.pending||app->held||
       !(cmd[0]=='d'?app->world.lastWatch():app->world.blackwater())){
      Serial.println("ERR finish interaction");return;
    }
    fence();app->idle=0;
    app->menu=app->map=app->journal=app->paused=false;lastUs=micros();
  } else if (!strcmp(cmd,"board")) {
    if(visit.player||journal.pending||app->world.city||!app->world.cityTrip()){
      Serial.println("ERR leave current visit");return;
    }
    fence();app->world.berth(1);app->idle=0;
    app->menu=app->map=app->journal=app->paused=false;lastUs=micros();
  } else if(n>=6&&n<=(cmd[0]=='f'?10:8)&&(!strncmp(cmd,"perf ",5)||!strncmp(cmd,"tune ",5)||!strncmp(cmd,"flow ",5))){
    int mask=0;
    for(size_t i=5;i<n;i++){
      if(cmd[i]<'0'||cmd[i]>'9'){Serial.println("ERR perf mask");return;}
      mask=10*mask+cmd[i]-'0';
    }
    if(mask>(cmd[0]=='t'?255:cmd[0]=='f'?32767:63)){Serial.println("ERR perf mask");return;}
    if(app->held||last.down||count){Serial.println("ERR finish interaction");return;}
    atlas::releaseFittings();history.release();
    if(cmd[0]=='f')app->pipeline(uint16_t(mask));
    else{
      app->pipeline(0);
      if(cmd[0]=='t')app->tuning=uint8_t(mask);
      else{app->perfMask=uint8_t(mask);app->tuning=0;}
    }
  } else if(n==7&&!strncmp(cmd,"flora ",6)&&arg>=0&&arg<=3){
    if(app->held||last.down||count){Serial.println("ERR finish interaction");return;}
    atlas::releaseFittings();history.release();
    app->flora=uint8_t(arg);
  } else if(n==10&&!strncmp(cmd,"sampling ",9)&&arg>=0&&arg<=7){
    if(app->held||last.down||count){Serial.println("ERR finish interaction");return;}
    atlas::releaseFittings();history.release();
    app->sampling=uint8_t(arg);
  } else if(n==4&&!strncmp(cmd,"fx ",3)&&arg>=0&&arg<=2){
    app->fx=arg;
  } else if(n>=9&&n<=11&&!strncmp(cmd,"mask ",5)&&std::strspn(cmd+5,"01")==n-5){
    app->fxMask=0;
    for(size_t i=0;i<n-5;i++)if(cmd[5+i]=='1')app->fxMask|=1u<<i;
  } else if (!strcmp(cmd,"tideworks")||(!strcmp(cmd,"return")&&app->world.city)) {
    if(journal.pending||(!strcmp(cmd,"tideworks")&&(visit.player||app->world.city))||!app->world.cityTrip()){
      Serial.println("ERR trip unavailable");return;
    }
    fence();app->menu=app->map=app->journal=app->paused=false;lastUs=micros();
  } else if ((n==8 && !strncmp(cmd,"orrery ",7) && arg>=1 && arg<=9)||!strcmp(cmd,"return")) {
    if(app->world.city){Serial.println("ERR exit city first");return;}
    fence();
    const bool ok=cmd[0]=='o'?visit.start(app,arg,journal.pending):visit.end(app);
    fence();
    lastUs=micros();
    if(!ok){Serial.println("ERR preview unavailable");return;}
  } else if (!strcmp(cmd,"rotate")) { fence(); app->rotate(); }
  else if (!strcmp(cmd,"recover")) {
    fence();
    atlas::Input i;
    i.recover=true;
    app->world.step(i);
  } else if (n==7 && !strncmp(cmd,"scene ",6) && arg>=0 && arg<atlas::Areas) {
    fence(); app->world.jump(arg);
  } else if (!strcmp(cmd,"pack 10")&&atlas::skin::PackCount>=9) {
    app->pack=10;
  } else if (n==6 && !strncmp(cmd,"pack ",5) && arg>=0 && arg<atlas::skin::PackCount+2) {
    app->pack=uint8_t(arg);
  } else if (n==7 && !strncmp(cmd,"style ",6) && arg>=0 && arg<=2) {
    app->style=atlas::Style(arg);
  } else if (n==9 && !strncmp(cmd,"quality ",8) && arg>=0 && arg<=3) {
    app->quality=atlas::Quality(arg);
  } else { Serial.println("ERR command"); return; }
  Serial.println("OK");
}
void receive() {
  static char line[32];
  static size_t n;
  for (int budget=32; budget && Serial.available(); --budget) {
    const int c=Serial.read();
    if(c=='\r') continue;
    if(c=='\n') {
      if(n && n<sizeof line) { line[n]=0; command(line); }
      n=0;
      return;
    }
    if(c<32 || c>126) n=sizeof line;
    else if(n<sizeof line) line[n++]=char(c);
  }
}
}

void setup() {
  // A status reply exceeds the UART FIFO. Queue it without blocking a
  // walking frame while the UART shifts the rest out at 115200 baud.
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  pinMode(0,INPUT_PULLUP);
  pinMode(21,OUTPUT);
  digitalWrite(21,LOW);
  for(int pin:{4,16,17}) { pinMode(pin,OUTPUT); digitalWrite(pin,HIGH); }
  if (!atlas::initRenderer()) { Serial.println("ERR renderer memory"); return; }
  if (!lcd.init()) { Serial.println("ERR display"); return; }
  lcd.setRotation(5);
  lcd.setColorDepth(16);
  lcd.setSwapBytes(false);
  lcd.initDMA();
  lcd.fillScreen(TFT_BLACK);
  if (lcd.width()!=320 || lcd.height()!=240) { Serial.println("ERR panel size"); return; }
  touchBus.begin(25,39,32,33);
  touchReady=touch.begin(touchBus);
  touch.setRotation(0);
  app=new(std::nothrow) atlas::App;
  if (!app || !selectBuffer(false)) { Serial.println("ERR startup memory"); return; }
  app->init(atlas::Style(ATLAS_MODE));
  app->pack=1;
  app->quality=atlas::Half;app->sampling=2; // fixed Half, Weave in Grow Ladder
  journal.begin(app->world);
  ready=true;
  lastRead=micros();
  present();
  digitalWrite(21,HIGH);
  status();
  lastUs=micros();
}

void loop() {
  if (!ready) { delay(1000); return; }
  receive();
  acquire();
#ifdef ATLAS_SECTOR
  if(local.active){local.run();delay(1);return;}
#endif
  if (bench.player) {
    if (count || last.down || !digitalRead(0)) bench.end(false);
    else bench.run();
  } else {
    const bool measure=count && !fenced;
    const uint32_t start=oldestSample;
    dispatch();
#ifdef ATLAS_SECTOR
    if(app->localWalk){local.enter();return;}
#endif
    uint32_t now=micros();
    app->advance(now-lastUs);
    lastUs=now;
    // A dispatch already in progress must reach a complete frame before
    // its age is recorded. Only unmeasured idle refreshes may yield.
    present(!measure,nullptr,measure,start);
    if(!visit.player)journal.service(app->world);
  }
  delay(1);
}
