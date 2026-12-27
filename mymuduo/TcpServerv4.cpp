#include "TcpServerv4.h"
#include "Logger.h"
#include "Acceptor.h"
#include "TcpConnection.h"
#include "EventLoopThreadPool.h"
#include "EventLoopv2.h"
#include "TcpConnectionv2.h"

#include <string>
#include <string.h>

TcpServerv4::TcpServerv4(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    TcpServerOption option
)
    : TcpServerv3(loop, listenAddr, nameArg, option)
    , threadPool_(new EventLoopThreadPool(loop, name_))
    , nextConnId_()
{

}

TcpServerv4::~TcpServerv4() {
    for (auto& item : connections_) {
        TcpConnectionPtr conn(item.second);
        item.second.reset();
        conn->getLoop()->runInLoop([conn]() {
            conn->connectDestroyed();
        });
    }
}

void TcpServerv4::start() {
    if (started_++ == 0) {
        threadPool_->start(threadInitCallback_);
        loop_->runInLoop([this]() {
            acceptor_->listen();
        });
    }
}

void TcpServerv4::setThreadNum(int numThreads) {
    threadPool_->setThreadNum(numThreads);
}

std::string TcpServerv4::getNextConnctionName() {
    char buf[64] = {0};
    snprintf(buf, sizeof(buf), "-%s#%d", ipPort_.c_str(), nextConnId_);
    nextConnId_++;

    std::string connName = name_ + buf;
    return connName;
}

void TcpServerv4::newConnection(int sockfd, const InetAddress& peerAddr) {
    EventLoop* ioLoop = threadPool_->getNextLoop();

    std::string connName = getNextConnctionName();
    LOG_INFO("TcpServer::newConnection [%s] - new connection [%s] from %s",
        name_.c_str(), connName.c_str(), peerAddr.toIpPort().c_str());

    sockaddr_in local;
    memset(&local, 0, sizeof(local));
    socklen_t addrlen = sizeof(local);
    if (getsockname(sockfd, (sockaddr*)&local, &addrlen) < 0) {
        LOG_ERROR("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

    TcpConnectionPtr conn(new TcpConnectionv2(
        ioLoop,
        connName,
        sockfd,
        localAddr,
        peerAddr
    ));
    connections_[connName] = conn;
    conn->setConnectionCallback(connectionCallback_);
    conn->setMessageCallback(messageCallback_);
    conn->setCloseCallback([this](const TcpConnectionPtr& connPtr){
        this->removeConnection(connPtr);
    });
    conn->setWriteCompleteCallback(writeCompleteCallback_);
    ioLoop->runInLoop([conn]() {
        conn->connectEstablished();
    });
}

void TcpServerv4::removeConnection(const TcpConnectionPtr& connPtr) {
    loop_->runInLoop([this, connPtr]() {
        this->removeConnectionInLoop(connPtr);
    });
}

void TcpServerv4::removeConnectionInLoop(const TcpConnectionPtr& connPtr) {
    LOG_INFO("TcpServerv3::removeConnectionInLoop [%s] - connection %s \n", name_.c_str(), connPtr->name().c_str());
    connections_.erase(connPtr->name());

    EventLoop* ioLoop = connPtr->getLoop();
    ioLoop->queueInLoop([connPtr]() {
        connPtr->connectDestroyed();
    });
}
