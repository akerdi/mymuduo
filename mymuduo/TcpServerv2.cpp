#include "TcpServerv2.h"
#include "Acceptor.h"

void TcpServerv2::start() {
    if (started_++ == 0) {
        // TODO
        // 确保acceptor 运行eventloop 的线程中
        // 当前模拟主线程以及传进来的eventloop 可能在另外线程中
        // 也就是2条线程, 确保Acceptor 是在EventLoop中
        // loop_->runInLoop([]() {

        // });

        TcpServer::acceptor_->listen();
    }
}
