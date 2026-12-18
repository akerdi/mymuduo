#pragma once

#include "TcpServer.h"

#include <atomic>

class TcpServerv2 : public TcpServer {
public:
    using Option = typename TcpServer::Option;

    TcpServerv2(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        Option option=TcpServer::kNoReusePort
    )
        : TcpServer(loop, listenAddr, nameArg, option)
        , started_(0)
    {

    }
    virtual ~TcpServerv2() {}
    void start();

protected:

    std::atomic_int started_;

};
