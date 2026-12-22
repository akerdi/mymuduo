#include "TcpServer.h"

#include "InetAddress.h"
#include "EventLoop.h"
#include "Acceptor.h"


TcpServer::TcpServer(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    TcpServerOption option
)
    : loop_(loop)
    , ipPort_(listenAddr.toIpPort())
    , name_(nameArg)
    , acceptor_(new Acceptor(loop, listenAddr, option==kReusePort))
{
    acceptor_->setNewConnectionCallback([](int sockfd, const InetAddress&) {

    });

}
TcpServer::~TcpServer() {

}



