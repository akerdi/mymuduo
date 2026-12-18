#include <iostream>
#include <unistd.h>
#include <sys/socket.h>

#include "TcpServer.h"
#include "Acceptor.h"
#include "Timestamp.h"
#include "Logger.h"
#include "Channel.h"

#include <memory>

template<class T>
class TcpServerExtends : public TcpServer<T> {
public:
    using Option = typename TcpServer<T>::Option;
    TcpServerExtends(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        Option option=TcpServer<T>::kNoReusePort
    )
        : TcpServer<T>(loop, listenAddr, nameArg, option)
    {

    }
    Acceptor<T>* getAcceptor() { return TcpServer<T>::acceptor_.get(); }
};

void test() {
    EventLoop loop;
    InetAddress address(18000);
    TcpServerExtends<Channel> server(&loop, address, "tcpserver");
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
