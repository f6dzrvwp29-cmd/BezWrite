#pragma once
#include <cerrno>
#include <cstdint>
#include <string_view>
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>

namespace bezwrite {
inline constexpr std::size_t diagnosticLogLimit=4*1024*1024;
// The caller serializes writes to this descriptor. A record is never split to fit.
inline bool appendDiagnosticLog(int fd,std::string_view record,std::error_code& error,
                                std::size_t limit=diagnosticLogLimit) {
    error.clear();
    struct stat status{};
    if(fstat(fd,&status)!=0){error={errno,std::generic_category()};return false;}
    if(!S_ISREG(status.st_mode)||status.st_size<0){error=std::make_error_code(std::errc::invalid_argument);return false;}
    if(static_cast<std::uintmax_t>(status.st_size)>limit||record.size()>limit-static_cast<std::size_t>(status.st_size)) {
        error=std::make_error_code(std::errc::file_too_large);return false;
    }
    while(!record.empty()) {
        const auto count=write(fd,record.data(),record.size());
        if(count<0&&errno==EINTR)continue;
        if(count<=0){error=count<0?std::error_code(errno,std::generic_category()):std::make_error_code(std::errc::io_error);return false;}
        record.remove_prefix(static_cast<std::size_t>(count));
    }
    return true;
}
}
