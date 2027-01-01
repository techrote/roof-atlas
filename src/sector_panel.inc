// Only the local PlatformIO environment includes a user's baked map.
// A release or CI build has neither the generated header nor this code.
struct SectorVisit {
  atlas::sector::State state;
  bool active=false,down=false,drag=false;
  Contact origin{};
  float drive=0,turn=0,look=0;
  uint16_t* scratch=nullptr;
  uint32_t frameUs=0,draws=0;

  void enter(){
    tail.close();fence();history.release();atlas::releaseFittings();
    tables=nullptr;weaveTiles=nullptr;
    scratch=atlas::sectorScratch();
    state.reset();drive=turn=look=0;down=drag=false;draws=0;
    active=true;app->localWalk=false;lastUs=micros();
  }
  void leave(){
    active=false;fence();lastUs=micros();
  }
  static void columns(void*,int x,int n,const uint16_t* src){
    const int h=app->height();
    acquire();
    lcd.waitDMA();
    for(int k=0;k<n*h;k++)dma[k]=uint16_t((src[k]>>8)|(src[k]<<8));
    lcd.setAddrWindow(x,0,n,h);
    lcd.writePixelsDMA(reinterpret_cast<const lgfx::swap565_t*>(dma),n*h);
  }
  void draw(){
    const auto before=micros();
    lcd.startWrite();
    atlas::sector::render(state,app->width(),app->height(),columns,nullptr,scratch,millis()*60u/1000u);
    lcd.waitDMA();lcd.endWrite();
    if(state.complete||state.target()>=0){
      lcd.setTextColor(TFT_WHITE,TFT_BLACK);
      lcd.setTextSize(1);
      lcd.setCursor(app->width()/2-30,app->height()-15);
      lcd.print(state.complete?" EXIT / TAP ":" TAP TO USE ");
    }
    frameUs=micros()-before;++draws;
  }
  void run(){
    if(fenced){
      if(!last.down)fenced=false;
    }else for(int i=0;i<count;i++){
      auto e=events[i];
      if(e.down&&!down){origin=e;down=true;drag=false;}
      if(e.down){
        int dx=e.x-origin.x,dy=e.y-origin.y;
        if(abs(dx)>8||abs(dy)>8)drag=true;
        if(drag){
          turn=constrain(dx/52.f,-1.f,1.f);
          const float up=constrain(-dy/54.f,-1.f,1.f);
          if(origin.x>app->width()*4/5)look=up;
          else drive=up;
        }
      }else if(down){
        down=false;turn=look=drive=0;
        if(!drag){
          if(e.atUs-origin.atUs>600000||state.complete){leave();return;}
          state.use();
        }
      }
    }
    count=0;
    const auto now=micros();
    state.step(std::min(.1f,(now-lastUs)*.000001f),drive,0,turn,look);
    lastUs=now;draw();
  }
  void report()const{
    Serial.printf("{\"type\":\"sector\",\"revision\":\"%s\",\"active\":%d,\"frames\":%u,"
      "\"x\":%.2f,\"y\":%.2f,\"feet\":%.2f,\"sector\":%d,\"target\":%d,\"frame_us\":%u,\"heap\":%u}\n",
      ATLAS_FW_REVISION,int(active),draws,state.x,state.y,state.z,state.sector,
      active?state.target():-1,frameUs,ESP.getFreeHeap());
  }
} local;
