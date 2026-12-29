#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <poll.h>
#include <string>
#include <unistd.h>

namespace bezwrite {
// Borrows a readiness-pipe reader. The caller owns and closes the descriptor.
inline std::string readHUDReply(int descriptor,std::chrono::milliseconds timeout,
                               const std::atomic<std::uint64_t>& generation,std::uint64_t expected) {
    std::string answer;
    const auto deadline=std::chrono::steady_clock::now()+timeout;
    while(answer.size()<2048&&answer.find('\n')==std::string::npos) {
        if(generation!=expected)return {};
        const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-std::chrono::steady_clock::now()).count();
        if(left<=0)break;
        // Poll briefly so cancellation does not wait for the full child timeout.
        pollfd item{descriptor,POLLIN,0};int result=poll(&item,1,int(std::min<std::int64_t>(left,50)));
        if(result<0&&errno==EINTR)continue;
        if(result<0)break;
        if(result==0)continue;
        std::array<char,256> bytes{};ssize_t count=read(descriptor,bytes.data(),std::min(bytes.size(),2048-answer.size()));
        if(count<0&&errno==EINTR)continue;
        if(count<=0)break;
        answer.append(bytes.data(),std::size_t(count));
    }
    return generation==expected?answer:std::string{};
}
}
