#import <Foundation/Foundation.h>
#include "MachReader.hpp"
#include "ProfileLoader.hpp"
#include <array>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
NSData* json(NSString* value){return [value dataUsingEncoding:NSUTF8StringEncoding];}
}
int main(int argc,char** argv) {
    @autoreleasepool {
        try {
            using namespace bezwrite;
            std::string reason;
            NSData* valid=json(@"{\"schema\":1,\"coordinates\":\"column-major-y-up-world-float32\",\"moduleUuid\":\"967C6E95-A58E-3802-ADB3-2CE1D85999C1\",\"moduleName\":\"UnityFramework\"}");
            auto profile=loadProfile(valid,reason);
            require(profile&&profile->moduleUuid&&profile->moduleName=="UnityFramework","Foundation profile parsing");
            require(!loadProfile(json(@"{\"schema\":true}"),reason),"boolean schema rejected");
            require(!loadProfile(json(@"not JSON"),reason),"malformed JSON rejected");
            require(!loadProfile([NSMutableData dataWithLength:1024*1024+1],reason),"oversized profile rejected");
            require(!loadProfile(json(@"{\"schema\":1,\"coordinates\":\"column-major-y-up-world-float32\",\"moduleUuid\":\"bad\"}"),reason),"invalid UUID rejected");
            std::array<std::uint64_t,3> source{0x1122334455667788ULL,0x8877665544332211ULL,42};
            const auto address=reinterpret_cast<Address>(source.data());
            MachReader memory;
            for(int i=0;i<16;++i) {
                require(memory.attachSelf(reason),"self task-port acquired");
                std::array<std::uint64_t,3> result{};
                require(memory.read(address,std::as_writable_bytes(std::span(result)))&&result==source,"Mach reads native process bytes");
                require(!memory.read(std::numeric_limits<Address>::max()-4,std::as_writable_bytes(std::span(result))),"overflowed native read rejected");
                require(argc>0&&memory.imageBase(std::filesystem::path(argv[0]).filename().string(),reason).has_value(),"dyld finds this executable");
                memory.detach();
                require(!memory.read(address,std::as_writable_bytes(std::span(result))),"detached reader refuses access");
            }
            require(!memory.attach(0,reason),"invalid external PID rejected");
            std::cout<<"PASS: Foundation profile parsing, malformed inputs; native Mach self-read, dyld lookup and repeated detach\n";
            return 0;
        }catch(const std::exception& error){std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;}
    }
}
