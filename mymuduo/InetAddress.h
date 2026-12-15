#pragma once

#include <netinet/in.h>
#include <string>

class InetAddress {
public:
    explicit InetAddress(uint16_t port=0, std::string ip="127.0.0.1");
    explicit InetAddress(const ::sockaddr_in& addr): addr_(addr) {}

    std::string toIp() const;
    uint16_t toPort() const;
    std::string toIpPort() const;

    const sockaddr_in* getSockAddr() const {
        return &addr_;
    }
    void setSockAddrInet(const sockaddr_in& addr) {
        addr_ = addr;
    }

private:
    sockaddr_in addr_;
};

// 服务器启动一个端口, 当accept 客户端连接后, N个socket 对应N个fd 文件描述符.

// explicit 不是"单参数专用" 解决隐式构造
// struct Point { Point(int, int) {} }
// void f(Point  p);
// f({1, 2}); # 导致隐式转化发生


// inet_pton：presentation → network，字符串 → 二进制
// inet_ntop：network → presentation，二进制 → 字符串
