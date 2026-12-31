#pragma once
#include "ReadOnly.hpp"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

namespace bezwrite {
// start/stop belong to the owning thread. The reader must outlive this worker.
class CaptureWorker {
public:
    explicit CaptureWorker(const MemoryReader& memory):memory_(memory){}
    ~CaptureWorker(){stop();}
    CaptureWorker(const CaptureWorker&)=delete;
    CaptureWorker& operator=(const CaptureWorker&)=delete;
    void start(Address,std::shared_ptr<const Profile>,CaptureOptions={});
    void stop();
    void setOptions(CaptureOptions);
    void setActive(bool active);
    std::shared_ptr<const Capture> latest() const;
private:
    const MemoryReader& memory_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::thread thread_;
    bool stopping_=true;
    bool active_=true;
    CaptureOptions options_;
    std::shared_ptr<const Capture> latest_;
};
}
