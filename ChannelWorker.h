#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <system_error>

namespace uhg::processing {
// One independent lane of the current callback. No samples are queued across
// callbacks. The caller owns the callable until finish() returns. Start and
// stop only while processing is quiescent.
class ChannelWorker {
 enum State { idle, offered, running };
 std::atomic<int> state{idle};
 std::mutex sleepLock;
 std::condition_variable wake;
 bool quitting=false;
 std::thread worker;
 void* context=nullptr;
 void (*render)(void*,int)=nullptr;
 int index=0;

 void claim(){
  int expected=offered;
  if(!state.compare_exchange_strong(expected,running,std::memory_order_acq_rel))return;
  render(context,index);
  state.store(idle,std::memory_order_release);
 }
 void loop(){
  for(;;){
   std::unique_lock<std::mutex> guard(sleepLock);
   wake.wait(guard,[this]{return quitting||state.load(std::memory_order_acquire)==offered;});
   if(quitting)return;
   guard.unlock();
   claim();
  }
 }
public:
 ~ChannelWorker(){stop();}
 void start(){
  stop();
  quitting=false;
  try{worker=std::thread([this]{loop();});}
  catch(const std::system_error&){/* keep serial fallback */}
 }
 void stop(){
  if(!worker.joinable())return;
  {std::lock_guard<std::mutex> guard(sleepLock);quitting=true;}
  wake.notify_one();
  worker.join();
 }
 template<class F> void offer(F& fn,int lane){
  context=&fn;index=lane;
  render=[](void* p,int i){(*static_cast<F*>(p))(i);};
  state.store(offered,std::memory_order_release);
  // A missed wake is harmless. The callback claims any unstarted job.
  if(worker.joinable())wake.notify_one();
 }
 void finish(){
  claim();
  while(state.load(std::memory_order_acquire)!=idle)std::this_thread::yield();
 }
 template<class F> void stereo(bool parallel,F& fn){
  if(!parallel||!worker.joinable()){fn(0);fn(1);return;}
  offer(fn,1);fn(0);finish();
 }
};
}
