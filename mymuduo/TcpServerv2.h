#pragma once

#include "TcpServer.h"

#include <atomic>

class TcpServerv2 : public TcpServer {
public:
    TcpServerv2(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    )
        : TcpServer(loop, listenAddr, nameArg, option)
        , started_(0)
    {

    }
    virtual ~TcpServerv2() {}
    virtual void start();

protected:

    std::atomic_int started_;

};
