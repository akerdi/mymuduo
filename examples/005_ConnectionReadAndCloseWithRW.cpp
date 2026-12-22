#include <iostream>

#include "TcpServerv3.h"
#include "Acceptor.h"
#include "Logger.h"
#include "TcpConnection.h"

class EchoServer {
public:
    EchoServer(
        EventLoop* loop,
        const InetAddress& addr,
        const std::string& name
    )
        : server_(loop, addr, name)
    {
        server_.setConnectionCallback([this](const TcpConnectionPtr& conn){
            this->onConnection(conn);
        });
        server_.setMessageCallback([this](
            const TcpConnectionPtr& conn,
            std::string& buf,
            Timestamp time) {
                this->onMessage(conn, buf, time);
            });
    }
    void start() {
        server_.start();
    }

private:

    void onConnection(const TcpConnectionPtr& conn) {
        if (conn->connected()) {
            LOG_INFO("%s new connection", __FUNCTION__);
            LOG_INFO("Connection UP: %s", conn->peerAddress().toIpPort().c_str());
        } else {
            LOG_INFO("%s connect shutdown!", __FUNCTION__);
        }
    }
    void onMessage(
        const TcpConnectionPtr& conn,
        std::string& buf,
        Timestamp time
    ) {
        conn->send(buf);
        conn->shutdown();
    }

    TcpServerv3 server_;
    EventLoop* loop_;
};

void test() {
    using namespace std;

    cout << "Connect and close" << endl;

    EventLoop loop;
    InetAddress address(18000);
    EchoServer server(&loop, address, "tcpServer");
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    loop.loop();
}

int main() {
    test();

    return 0;
}
