#include <iostream>

#include "TcpServer.h"
#include "EventLoop.h"


void test() {
    InetAddress addr(18000, "127.0.0.1");
    EventLoop loop;
    TcpServer server(&loop, addr, "TcpServer_test");
}

int main() {
    std::cout << "TcpServer test" << std::endl;

    test();

    return 0;
}
