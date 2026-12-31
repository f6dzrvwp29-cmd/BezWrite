#include "CaptureWorker.hpp"
#include <stdexcept>

namespace bezwrite {
void CaptureWorker::start(Address base,std::shared_ptr<const Profile> profile,CaptureOptions options) {
    stop();
    if(base<0x10000||!profile||!profile->moduleUuid)
        throw std::invalid_argument("CaptureWorker requires a module base and pinned UUID");
    {std::lock_guard lock(mutex_);stopping_=false;options_=options;}
    try {
        thread_=std::thread([this,base,profile=std::move(profile)] {
            for(;;) {
                CaptureOptions options;
                {
                    std::unique_lock lock(mutex_);
                    wake_.wait(lock,[this]{return stopping_||active_;});
                    if(stopping_)return;
                    options=options_;
                }
                const auto started=std::chrono::steady_clock::now();
                auto result=std::make_shared<Capture>();
                try {*result=SnapshotReader(memory_).capture(base,*profile,options);}
                catch(const std::exception&) {
                    result->frame={};result->frame.captured=started;
                    result->frame.status="Ошибка фонового чтения";
                }
                const auto cadence=result->frame.valid?std::chrono::milliseconds(8):std::chrono::milliseconds(120);
                // Invalid captures replace the previous frame as well.
                std::unique_lock lock(mutex_);
                if(stopping_)return;
                if(active_)latest_=std::move(result);else latest_.reset();
                wake_.wait_until(lock,started+cadence,[this]{return stopping_||!active_;});
                if(stopping_)return;
            }
        });
    }catch(...) {std::lock_guard lock(mutex_);stopping_=true;throw;}
}
void CaptureWorker::stop() {
    {std::lock_guard lock(mutex_);stopping_=true;}
    wake_.notify_all();
    if(thread_.joinable())thread_.join();
    std::lock_guard lock(mutex_);latest_.reset();
}
void CaptureWorker::setOptions(CaptureOptions options) {
    std::lock_guard lock(mutex_);options_=options;
}
void CaptureWorker::setActive(bool active) {
    bool notify=false;
    {
        std::lock_guard lock(mutex_);
        if(active_!=active) {
            active_=active;
            if(!active_)latest_.reset();
            notify=true;
        }
    }
    if(notify)wake_.notify_all();
}
std::shared_ptr<const Capture> CaptureWorker::latest() const {
    std::lock_guard lock(mutex_);return latest_;
}
}
