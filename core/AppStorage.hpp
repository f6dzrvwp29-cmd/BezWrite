#pragma once
#include <filesystem>
#include <system_error>

namespace bezwrite {
inline bool prepareDataDirectory(const std::filesystem::path& directory,std::error_code& error) {
    error.clear();
    if(directory.empty()||!directory.is_absolute()) {
        error=std::make_error_code(std::errc::invalid_argument);return false;
    }
    std::filesystem::create_directories(directory,error);
    if(error)return false;
    if(!std::filesystem::is_directory(directory,error)) {
        if(!error)error=std::make_error_code(std::errc::not_a_directory);
        return false;
    }
    return true;
}
}
