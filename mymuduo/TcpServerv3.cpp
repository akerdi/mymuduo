#include "TcpServerv3.h"
#include "Logger.h"
#include "Acceptor.h"
#include "TcpConnection.h"
#include "EventLoopThreadPool.h"

#include <string.h>
#include <string>

TcpServerv3::TcpServerv3(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    TcpServerOption option
)
    : TcpServerv2(loop, listenAddr, nameArg, option)
    , connectionCallback_()
    , messageCallback_()
{
    acceptor_->setNewConnectionCallback([this](int sockfd, const InetAddress& peerAddr) {
        this->newConnection(sockfd, peerAddr);
    });
}

void TcpServerv3::newConnection(int sockfd, const InetAddress& peerAddr) {
    std::string connName = name_ + ipPort_.c_str();

    LOG_INFO("TcpServer::newConnection [%s] - new connection [%s] from %s",
        name_.c_str(), connName.c_str(), peerAddr.toIpPort().c_str());

    sockaddr_in local;
    memset(&local, 0, sizeof(local));
    socklen_t addrlen = sizeof(local);
    if (getsockname(sockfd, (sockaddr*)&local, &addrlen) < 0) {
        LOG_ERROR("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

    TcpConnectionPtr conn(new TcpConnection(
        loop_,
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
    conn->connectEstablished();
}

void TcpServerv3::removeConnection(const TcpConnectionPtr& connPtr) {
    this->removeConnectionInLoop(connPtr);
}

void TcpServerv3::removeConnectionInLoop(const TcpConnectionPtr& connPtr) {
    LOG_INFO("TcpServerv3::removeConnectionInLoop [%s] - connection %s \n", name_.c_str(), connPtr->name().c_str());
    connections_.erase(connPtr->name());
    // TODO
    connPtr->connectDestroyed();


}
