#include "Acceptor.h"
#include "SocketsOps.h"

Acceptor::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddr,
    bool reuseport
)
    : loop_(loop)
    , acceptSocket_(mymuduo::sockets::createNonblockingOrDie(AF_INET))
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(reuseport);
    acceptSocket_.bindAddress(listenAddr);
}

Acceptor::~Acceptor() {

}
