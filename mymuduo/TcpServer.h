#pragma once

#include "noncopyable.h"
#include "EventLoop.h"
#include "InetAddress.h"

#include <string>
#include <memory>

class Acceptor;
class TcpServer : noncopyable {
public:
    enum Option { kNoReusePort, kReusePort };
    TcpServer(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        Option option=kNoReusePort
    );
    virtual ~TcpServer();

protected:

    EventLoop* loop_;
    const std::string ipPort_;
    const std::string name_;
    std::unique_ptr<Acceptor> acceptor_;

};
