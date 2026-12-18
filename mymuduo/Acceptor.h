#pragma once

#include "noncopyable.h"
#include "Socket.h"
#include "SocketsOps.h"
#include "Timestamp.h"
#include "Logger.h"

#include <functional>
#include <unistd.h>

class InetAddress;
class EventLoop;
class Channel;
template<class T=Channel>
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
    void listen();

    T& getChannel() { return *acceptChannel_; }

protected:

    void handleRead();

    EventLoop* loop_;
    Socket acceptSocket_;
    std::unique_ptr<T> acceptChannel_;
    NewConnectionCallback newConnectionCallback_;
    bool listenning_;
};

template<class T>
Acceptor<T>::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddr,
    bool reuseport
)
    : loop_(loop)
    , acceptSocket_(mymuduo::sockets::createNonblockingOrDie(AF_INET))
    , acceptChannel_(new T(loop, acceptSocket_.fd()))
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(reuseport);
    acceptSocket_.bindAddress(listenAddr);

    acceptChannel_->setReadCallback([&](Timestamp t) {
        this->handleRead();
    });
}
template<class T>
Acceptor<T>::~Acceptor() {

}
template<class T>
void Acceptor<T>::listen() {
    listenning_ = true;
    acceptSocket_.listen();
    acceptChannel_->enableReading();
}

template<class T>
void Acceptor<T>::handleRead() {
    InetAddress peerAddr;
    int connfd = acceptSocket_.accept(&peerAddr);
    if (connfd >= 0) {
        if (newConnectionCallback_) {
            newConnectionCallback_(connfd, peerAddr);
        } else {
            close(connfd);
        }
    } else {
        LOG_ERROR("%s:%s:%d accept error: %d\n", __FILE__, __FUNCTION__, __LINE__, errno);
        if (errno == EMFILE) {
            LOG_ERROR("%s:%s:%d accept reached limit \n", __FILE__, __FUNCTION__, __LINE__);
        }
    }
}
