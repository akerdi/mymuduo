#include "TcpServer.h"

#include "InetAddress.h"
#include "EventLoop.h"
#include "Acceptor.h"


TcpServer::TcpServer(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    Option option
)
    : loop_(loop)
    , ipPort_(listenAddr.toIpPort())
    , name_(nameArg)
    , acceptor_(new Acceptor(loop, listenAddr, option==kReusePort))
{

}
TcpServer::~TcpServer() {

}

