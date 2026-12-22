#pragma once

#include "noncopyable.h"
#include "EventLoop.h"
#include "InetAddress.h"

#include <string>
#include <memory>

enum TcpServerOption { kNoReusePort, kReusePort };

class Acceptor;
class TcpServer : noncopyable {
public:
    TcpServer(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    );
    virtual ~TcpServer();

protected:

    EventLoop* loop_;
    const std::string ipPort_;
    const std::string name_;
    std::unique_ptr<Acceptor> acceptor_;

};
