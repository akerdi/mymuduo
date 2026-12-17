#include "Acceptor.h"
#include "SocketsOps.h"
#include "InetAddress.h"
#include "Logger.h"

#include <unistd.h>

Acceptor::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddr,
    bool reuseport
)
    : loop_(loop)
    , acceptSocket_(mymuduo::sockets::createNonblockingOrDie(AF_INET))
    , acceptChannel_(loop, acceptSocket_.fd())
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(reuseport);
    acceptSocket_.bindAddress(listenAddr);

    acceptChannel_.setReadCallback([&](Timestamp t) {
        this->handleRead();
    });
}

Acceptor::~Acceptor() {

}

void Acceptor::listen() {
    listenning_ = true;
    acceptSocket_.listen();
    acceptChannel_.enableReading();
}

void Acceptor::handleRead() {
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
