#include <iostream>

#include "TcpServerv4.h"
#include "Acceptor.h"
#include "Logger.h"
#include "TcpConnection.h"
#include "EventLoopv2.h"

template<class T>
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
    void setThreadNum(int numThreads) {
        server_.setThreadNum(numThreads);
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

    T server_;
    EventLoop* loop_;
};


void testv4() {
    using namespace std;

    cout << "Connect and close" << endl;

    EventLoopv2 loop;
    InetAddress address(18000);
    EchoServer<TcpServerv4> server(&loop, address, "tcpServer");
    server.setThreadNum(3);
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    loop.loop();
}

void testv3() {
    using namespace std;

    cout << "Connect and close example" << endl;

    EventLoop loop;
    InetAddress address(18000);
    EchoServer<TcpServerv3> server(&loop, address, "tcpServer");
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    loop.loop();
}

int main() {
    // testv3();

    testv4();

    return 0;
}
