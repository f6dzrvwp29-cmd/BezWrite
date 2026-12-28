#include "CaptureWorker.hpp"
#include <atomic>
#include <functional>
#include <stdexcept>

namespace {
void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
struct SwitchableMemory final:bezwrite::MemoryReader {
    const bezwrite::MemoryReader& source;
    std::atomic<bool> fail=false;
    mutable std::atomic<unsigned> calls=0;
    explicit SwitchableMemory(const bezwrite::MemoryReader& reader):source(reader){}
    bool read(bezwrite::Address address,std::span<std::byte> bytes)const override {
        ++calls;return !fail.load()&&source.read(address,bytes);
    }
};
void await(const std::function<bool()>& predicate) {
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(!predicate()) {
        require(std::chrono::steady_clock::now()<deadline,"worker timed out");
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}
}
void workerChecks(const bezwrite::MemoryReader& source,bezwrite::Address base,const bezwrite::Profile& profile) {
    using namespace bezwrite;
    SwitchableMemory memory(source);CaptureWorker worker(memory);
    auto p=std::make_shared<const Profile>(profile);
    worker.start(base,p);
    await([&]{auto c=worker.latest();return c&&c->frame.valid;});
    auto first=worker.latest();
    require(first->frame.entities.size()==2,"worker decodes actual fixture snapshot");
    // No render calls or UI pump occur during these checks.
    await([&]{return worker.latest()!=first;});
    memory.fail=true;
    await([&]{auto c=worker.latest();return c&&!c->frame.valid;});
    require(first->frame.valid&&first->frame.entities.size()==2,"published snapshots remain immutable");
    require(worker.latest()->frame.entities.empty(),"failed capture replaces valid entities");
    worker.stop();require(!worker.latest(),"stop clears published snapshot");
    auto calls=memory.calls.load();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    require(memory.calls==calls,"stopped worker performs no reads");
    memory.fail=false;worker.start(base,p);
    await([&]{auto c=worker.latest();return c&&c->frame.valid;});
    for(int i=0;i<100;++i)worker.setOptions({bool(i%2),bool(i%3)});
    worker.stop();worker.stop();
    auto wrong=profile;(*wrong.moduleUuid)[0]^=0xff;
    worker.start(base,std::make_shared<const Profile>(wrong));
    await([&]{return bool(worker.latest());});
    require(!worker.latest()->frame.valid,"background reader rejects mismatched build");
    worker.stop();
    auto unknown=profile;unknown.moduleUuid.reset();bool rejected=false;
    try {worker.start(base,std::make_shared<const Profile>(unknown));}
    catch(const std::invalid_argument&){rejected=true;}
    require(rejected&&!worker.latest(),"unknown identity cannot start background reader");
    // Destruction while running must join before the underlying reader dies.
    {CaptureWorker scoped(memory);scoped.start(base,p);await([&]{return bool(scoped.latest());});}
    calls=memory.calls.load();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    require(memory.calls==calls,"destructor joins active reader");
}
