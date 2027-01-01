#pragma once

// Single-slot worker for a renderer which already owns the strip memory.
// Both signals are barriers. Only the calling task owns touch, SPI and DMA.
#if defined(ARDUINO)
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#else
#include <condition_variable>
#include <mutex>
#include <thread>
#endif

namespace atlas {
class StripWorker {
  using Run=void(*)(void*);
  Run fn=nullptr;
  void* arg=nullptr;
#if defined(ARDUINO)
  TaskHandle_t task=nullptr;
  SemaphoreHandle_t finished=nullptr;
  static void loop(void* p){
    auto& worker=*static_cast<StripWorker*>(p);
    for(;;){
      ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
      worker.fn(worker.arg);
      xSemaphoreGive(worker.finished);
    }
  }
#else
  std::mutex gate;
  std::condition_variable changed;
  bool stop=false,marked=false;
  void loop(){
    std::unique_lock<std::mutex> lock(gate);
    while(true){
      changed.wait(lock,[this]{return stop||fn;});
      if(stop)return;
      lock.unlock();
      fn(arg);
      lock.lock();
      fn=nullptr;
      changed.notify_one();
    }
  }
  std::thread task{&StripWorker::loop,this};
#endif
public:
#if defined(ARDUINO)
  StripWorker(){
#if !CONFIG_FREERTOS_UNICORE
    // A chained job publishes two milestones. The second must not be
    // lost if it finishes before the main core consumes the first.
    finished=xSemaphoreCreateCounting(2,0);
    if(finished&&xTaskCreatePinnedToCore(loop,"garden",6144,this,1,&task,1-xPortGetCoreID())!=pdPASS){
      vSemaphoreDelete(finished);
      finished=nullptr;
      task=nullptr;
    }
#endif
  }
  bool ready()const{return task!=nullptr;}
  unsigned margin()const{return task?uxTaskGetStackHighWaterMark(task):0;}
  void begin(Run run,void* p){
    fn=run;arg=p;
    xTaskNotifyGive(task);
  }
  void mark(){xSemaphoreGive(finished);}
  template<typename Service> void join(Service service){
    while(xSemaphoreTake(finished,1)!=pdTRUE)service();
  }
#else
  ~StripWorker(){
    {std::lock_guard<std::mutex> lock(gate);stop=true;changed.notify_one();}
    task.join();
  }
  bool ready()const{return true;}
  unsigned margin()const{return 0;}
  void begin(Run run,void* p){
    std::lock_guard<std::mutex> lock(gate);
    fn=run;arg=p;
    changed.notify_one();
  }
  void mark(){
    std::lock_guard<std::mutex> lock(gate);marked=true;changed.notify_one();
  }
  template<typename Service> void join(Service){
    std::unique_lock<std::mutex> lock(gate);
    changed.wait(lock,[this]{return marked||!fn;});
    marked=false;
  }
#endif
};
}
