#include <iostream>

#include "TcpServerv2.h"
#include "Acceptor.h"
#include "Logger.h"
#include "EventLoop.h"


void test() {
    using namespace std;

    cout << 444 << endl;

    EventLoop loop;
    InetAddress address(18000);
    TcpServerv2 server(&loop, address, "tcpServer");
    server.start();

    LOG_INFO("server start on port: %d", 18000);

    loop.loop();
}

int main() {
    test();

    return 0;
}