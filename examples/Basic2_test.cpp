#include <iostream>
#include <unistd.h>
#include <sys/socket.h>

#include "TcpServer.h"
#include "Acceptor.h"
#include "Timestamp.h"
#include "Logger.h"
#include "EventLoop.h"

class TcpServerExtends : public TcpServer {
public:
    TcpServerExtends(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    )
        : TcpServer(loop, listenAddr, nameArg, option)
    {

    }
    Acceptor* getAcceptor() { return acceptor_.get(); }
};

void test() {
    EventLoop loop;
    InetAddress address(18000);
    TcpServerExtends server(&loop, address, "tcpserver");
    server.getAcceptor()->listen();
    LOG_INFO("server listenning on port: %d", 18000);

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
