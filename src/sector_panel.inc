// Only the local PlatformIO environment includes a user's baked map.
// A release or CI build has neither the generated header nor this code.
struct SectorVisit {
  atlas::sector::State state;
  bool active=false,down=false,drag=false,running=false;
  Contact origin{};
  float drive=0,turn=0,look=0;
  uint16_t* scratch=nullptr;
  uint32_t frameUs=0,draws=0;
  unsigned mode=7;
#ifdef ATLAS_HAS_KEY_DATA
  static constexpr int MapId=atlas::sector::MapNumber;
#else
  static constexpr int MapId=1;
#endif

  void enter(){
    tail.close();fence();history.release();atlas::releaseFittings();
    tables=nullptr;weaveTiles=nullptr;
    scratch=atlas::sectorScratch();
    state.reset();drive=turn=look=0;down=drag=running=false;draws=0;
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
  void draw(unsigned timeTick){
    const auto before=micros();
    lcd.startWrite();
    atlas::sector::render(state,app->width(),app->height(),columns,nullptr,scratch,timeTick,mode);
    lcd.waitDMA();lcd.endWrite();
    const int target=state.target();
    lcd.setTextColor(TFT_WHITE,TFT_BLACK);
    lcd.setTextSize(1);lcd.setCursor(app->width()-40,5);
    lcd.print(mode&16?" LIGHT":" GLOOM");
#if defined(ATLAS_SECTOR_PROPS)
    if(state.items){
      lcd.setCursor(45,7);lcd.printf("+%d",state.items);
    }
#else
    if(state.keysMask){
      lcd.setCursor(5,6);
      if(state.keysMask&1)lcd.print(" RED ");
      if(state.keysMask&2)lcd.print(" BLUE ");
    }
#endif
    if(running){
      lcd.setTextColor(TFT_WHITE,TFT_BLACK);
      lcd.setTextSize(1);lcd.setCursor(app->width()-70,5);lcd.print("RUN");
    }
    if(state.complete||target>=0){
      lcd.setTextColor(TFT_WHITE,TFT_BLACK);
      lcd.setTextSize(1);
      const int locked=state.locked(target);
      const char* msg=state.complete?" EXIT / TAP ":locked==1?" NEED RED KEY ":
                      locked==2?" NEED BLUE KEY ":" TAP TO USE ";
      lcd.setCursor(app->width()/2-3*int(std::strlen(msg)),app->height()-15);
      lcd.print(msg);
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
          else{drive=up;running=MapId==2&&dy<=-82;}
        }
      }else if(down){
        down=running=false;turn=look=drive=0;
        if(!drag){
          if(e.atUs-origin.atUs>600000||state.complete){leave();return;}
          if(origin.x>app->width()-64&&origin.y<32)mode^=16;
          else state.use();
        }
      }
    }
    count=0;
    const auto now=micros();
    state.step(std::min(.1f,(now-lastUs)*.000001f),drive,0,turn,look,running);
    lastUs=now;draw(now/16667u);
  }
  // Paired motion from the map start. Copy the visit, including all
  // moving floors and cards. Keep serial output outside the timed frames.
  void compare(unsigned test){
    const auto saved=state;
    const auto previous=mode;
    const unsigned oldDraws=draws;
    mode=test;state.reset();draw(0);
    constexpr int N=48;
    uint32_t periods[N];
    const uint32_t begin=micros();
    uint32_t lastFrame=begin;
    int n=0;
    for(;n<N;++n){
      state.step(.05f,n<24?.85f:0.f,0,n<24?0.f:n<36?.85f:-.85f,0);
      draw(n*3);delay(1);
      const uint32_t now=micros();
      periods[n]=now-lastFrame;lastFrame=now;
      if(last.down||count){++n;break;}
    }
    Serial.printf("{\"type\":\"local-motion\",\"revision\":\"%s\",\"map\":%d,"
        "\"width\":%d,\"dma_pixels\":%d,\"mode\":%u,\"frames\":%d,\"wall_us\":%u,"
        "\"end\":[%.2f,%.2f,%d],\"heap\":%u,\"period_us\":[",ATLAS_FW_REVISION,MapId,
        app->width(),dmaCapacity,mode,n,lastFrame-begin,state.x,state.y,state.sector,ESP.getFreeHeap());
    for(int i=0;i<n;++i)Serial.printf("%s%u",i?",":"",periods[i]);
    Serial.println("]}");
    mode=previous;draws=oldDraws;state=saved;
    down=drag=running=false;drive=turn=look=0;fence();lastUs=micros();
  }
  void report()const{
    int items=0,props=0;
#if defined(ATLAS_SECTOR_PROPS)
    items=state.items;props=atlas::sector::PropCount;
#endif
    Serial.printf("{\"type\":\"sector\",\"revision\":\"%s\",\"active\":%d,\"frames\":%u,\"items\":%d,\"props\":%d,\"art\":\"" ATLAS_SECTOR_ART "\",\"data\":\"" ATLAS_SECTOR_DATA "\",\"map\":%d,\"keys\":%d,\"mode\":%u,"
      "\"x\":%.2f,\"y\":%.2f,\"feet\":%.2f,\"sector\":%d,\"target\":%d,\"frame_us\":%u,\"heap\":%u}\n",
      ATLAS_FW_REVISION,int(active),draws,items,props,MapId,int(state.keysMask),mode,state.x,state.y,state.z,state.sector,
      active?state.target():-1,frameUs,ESP.getFreeHeap());
  }
} local;
