#pragma once

#include "TcpServer.h"

#include <atomic>

class Channel;
template <class T=Channel>
class TcpServerv2 : public TcpServer<T> {
public:
    using Option = typename TcpServer<T>::Option;
    TcpServerv2(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        Option option=TcpServer<T>::kNoReusePort
    )
        : TcpServer<T>(loop, listenAddr, nameArg, option)
    {

    };
    virtual ~TcpServerv2();
    virtual void start();

protected:

    std::atomic_int started_;

};


template<class T>
void TcpServerv2<T>::start() {
    if (started_++ == 0) {
        TcpServer<T>::acceptor_->listen();
    }
}
