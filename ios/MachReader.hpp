#pragma once
#include "ReadOnly.hpp"
#include <mach/mach.h>
#include <mutex>
#include <string_view>
namespace bezwrite {
class MachReader final:public MemoryReader {
public:
    ~MachReader()override {detach();}
    bool attachSelf(std::string& reason);
    bool attach(int pid,std::string& reason);
    void detach();
    std::optional<Address> imageBase(std::string_view basename,std::string& reason)const;
    bool read(Address,std::span<std::byte>)const override;
private:
    mutable std::mutex mutex_;
    mach_port_t task_=MACH_PORT_NULL;
};
}
