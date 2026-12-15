#pragma once

#include "noncopyable.h"
#include "Socket.h"

#include <functional>

class InetAddress;
class EventLoop;
class Acceptor : noncopyable {
public:
    using NewConnectionCallback = std::function<void(int sockfd, const InetAddress&)>;

    Acceptor(
        EventLoop* loop,
        const InetAddress& listenAddr,
        bool reuseport
    );
    ~Acceptor();

    void setNewConnectionCallback(const NewConnectionCallback& cb) { newConnectionCallback_ = cb; }
    bool listenning() const { return listenning_; }

protected:
    EventLoop* loop_;
    Socket acceptSocket_;
    NewConnectionCallback newConnectionCallback_;
    bool listenning_;
};
