#pragma once

#include "noncopyable.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "Acceptor.h"

#include <string>
#include <memory>

class Channel;
template<class T=Channel>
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
    std::unique_ptr<Acceptor<T>> acceptor_;

};

template <class T>
TcpServer<T>::TcpServer(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    Option option
)
    : loop_(loop)
    , ipPort_(listenAddr.toIpPort())
    , name_(nameArg)
    , acceptor_(new Acceptor<T>(loop, listenAddr, option==kReusePort))
{

}
template<class T>
TcpServer<T>::~TcpServer() {

}
