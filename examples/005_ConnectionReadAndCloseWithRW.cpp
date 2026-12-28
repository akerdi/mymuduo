#include <iostream>
#include <signal.h>

#include "TcpServerv4.h"
#include "Acceptor.h"
#include "Logger.h"
#include "TcpConnection.h"
#include "EventLoopv2.h"
#include "Buffer.h"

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
            Buffer* buf,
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
        Buffer* buf,
        Timestamp time
    ) {
        conn->send(buf->retrieveAllAsString());
        conn->shutdown();
    }

    T server_;
    EventLoop* loop_;
};

int addsig(int sig, void(*handler)(int)) {
    struct sigaction sa{};
    sa.sa_handler = handler;
    sigfillset(&sa.sa_mask);

    int ret = sigaction(sig, &sa, NULL);
    return ret;
}
EventLoopv2* loop_;
void sig_handler(int sig) {
    std::cout << __FUNCTION__ << " - signal::: " << sig << std::endl;
    loop_->quit();
}


void testv4() {
    using namespace std;

    addsig(SIGINT, sig_handler);

    EventLoopv2 loop;
    loop_ = &loop;
    InetAddress address(18000);
    EchoServer<TcpServerv4> server(&loop, address, "tcpServer");
    server.setThreadNum(3);
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    loop.loop(); // <-
    /* -> */ LOG_DEBUG("loop quiting...");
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
