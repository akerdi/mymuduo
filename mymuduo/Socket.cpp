#include "Socket.h"
#include "InetAddress.h"

#include <unistd.h>
#include <netinet/tcp.h>
#include "Logger.h"

Socket::~Socket() {
    LOG_INFO("Socket(%d) dtor...", sockfd_);
    close(sockfd_);
}

void Socket::listen() {
    if (0 != ::listen(sockfd_, 10)) {
        LOG_FATAL("listen sockfd: %d fail\n", sockfd_);
    }
}
int Socket::accept(InetAddress* peerAddr) {
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    int connfd = accept4(sockfd_, (sockaddr*)&addr, &len, SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (-1 != connfd) {
        peerAddr->setSockAddrInet(addr);
    }
    return connfd;
}

void Socket::shutdownWrite() {
    if (shutdown(sockfd_, SHUT_WR) < 0) {
        LOG_ERROR("shutdownWrite error");
    }
}

void Socket::bindAddress(const InetAddress& localAddr) {
    if (0 != bind(sockfd_, (const sockaddr*)localAddr.getSockAddr(), sizeof(sockaddr_in))) {
        perror("bindAddrss");
        exit(1);
    }
}

// Tcp 中Nagle 算法, 在已发送但尚未被确认的数据在途时
// 他会把后续的小块发送数据先缓冲起来, 等到积累到足够多合并成一个更大的包发出
void Socket::setTcpNoDelay(bool on) {
    int optval = on ? 1 : 0;
    // IPPROTO_TCP（TCP 层级）：专用于 TCP 协议自身的选项。所有以 TCP_ 开头的选项（如 TCP_NODELAY、TCP_KEEPIDLE）都属于这一层，由 TCP/IP 内部代码解释
    setsockopt(sockfd_, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval));
}
// 防止服务器重连报timeout
void Socket::setReuseAddr(bool on) {
    int optval = on ? 1 : 0;
    setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));
}
// 支持多个进程连在同一个port
// linux 底层做调度
void Socket::setReusePort(bool on) {
    int optval = on ? 1 : 0;
    setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval));
}
// SO_KEEPALIVE 的作用是让内核主动探测一条空闲的 TCP 连接对端是否还活着
// 比如对方内核断电/断网 这种失联情况, 在2h之后发出fin 探测是否还存活
void Socket::setKeepAlive(bool on) {
    int optval = on ? 1 : 0;
    setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval));
}
