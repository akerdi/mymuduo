#include <iostream>
#include <unistd.h>

#include "TcpServerv2.h"
#include "Logger.h"
#include "Acceptor.h"
#include "EventLoop.h"

class TcpServerExtends : public TcpServerv2 {
public:
    TcpServerExtends(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    )
        : TcpServerv2(loop, listenAddr, nameArg, option)
    {

    }
    Acceptor* getAcceptor() { return acceptor_.get(); }
};

void test() {
    EventLoop loop;
    InetAddress address(18000);
    TcpServerExtends server(&loop, address, "tcpServer");
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    for (;;) {
        int connfd = accept(server.getAcceptor()->getChannel().fd(), (sockaddr*)&addr, &len);
        if (connfd > 0) {
            LOG_INFO("client access: %d", connfd);
        }
        sleep(5);
    }
}

int main() {
    test();

    return 0;
}
