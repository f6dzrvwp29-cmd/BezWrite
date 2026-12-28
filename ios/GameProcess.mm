#include "GameProcess.hpp"
#import <Foundation/Foundation.h>
#include <array>
#include <cstdint>
#include <vector>
#include <unistd.h>
// libproc ABI: Apple libproc.h; also declared by TrollSpeed's public headers.
extern "C" int proc_listallpids(void*,int);
extern "C" int proc_pidpath(int,void*,std::uint32_t);
namespace bezwrite {
int findGameProcess(std::string& reason) {
    int capacity=proc_listallpids(nullptr,0);
    if(capacity<=0||capacity>65536){reason="Не удалось получить список процессов";return 0;}
    std::vector<pid_t> pids(std::size_t(capacity)+64);
    int count=proc_listallpids(pids.data(),int(pids.size()*sizeof(pid_t)));
    if(count<=0||std::size_t(count)>pids.size()){reason="Список процессов недоступен или изменился";return 0;}
    int found=0;
    for(int i=0;i<count;++i) {
        if(pids[i]<=0||pids[i]==getpid())continue;
        std::array<char,4096> path{};
        if(proc_pidpath(pids[i],path.data(),path.size())<=0)continue;
        path.back()=0;NSString* executable=[NSString stringWithUTF8String:path.data()];
        if(![executable.lastPathComponent isEqualToString:@"Standoff2"])continue;
        NSDictionary* info=[NSDictionary dictionaryWithContentsOfFile:[executable.stringByDeletingLastPathComponent stringByAppendingPathComponent:@"Info.plist"]];
        if(![info[@"CFBundleIdentifier"] isEqualToString:@"com.axlebolt.standoff2"])continue;
        if(found&&found!=pids[i]){reason="Найдено несколько процессов Standoff 2";return 0;}
        found=pids[i];
    }
    reason=found?"Процесс Standoff 2 найден":"Ожидаем запуск Standoff 2";return found;
}
}
