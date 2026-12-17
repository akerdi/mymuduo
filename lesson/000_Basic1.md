# Basic1

TcpServer 为对外暴露的类, 客户根据这个类来获取Tcp服务.

第一章主要介绍准备基础内容: Socket / InetAddress / Acceptor 等类.

## InetAdress

InetAddress 负责管理ip 和port 生成sockaddr_in 对象.

```cpp
class InetAddress {
public:
    explicit InetAddress(uint16_t port=0, std::string ip="127.0.0.1") {
        memset(&addr_, 0, sizeof(addr_));
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr.s_addr) != 1) {
            perror("inet_pton");
            exit(1);
        }
    }
    explicit InetAddress(const ::sockaddr_in& addr): addr_(addr) {}
    const sockaddr_in* getSockAddr() const {
        return &addr_;
    }
```

主要是 `const sockaddr_in* (*getSockAddr)()` 将管理的sockaddr_in 暴露出去使用.

构造函数使用explicit 描述, 防止空参数或者单参数发生隐式转换问题, 这里指明就要用对应构造函数生成.

> inet_pton：presentation → network，字符串 → 二进制 \
> inet_ntop：network → presentation，二进制 → 字符串

## Socket

Socket 类用来接收管理传入的sockfd 对象. 该类负责提供对sockfd 对象的 属性设置, 如设置 TCP_NODELAY (tcp) / SO_REUSEADDR / SO_REUSEPORT / SO_KEEPALIVE 等配置.

```cpp
// Tcp 中Nagle 算法, 在已发送但尚未被确认的数据在途时
// 他会把后续的小块发送数据先缓冲起来, 等到积累到足够多合并成一个更大的包发出
void Socket::setTcpNoDelay(bool on);
// 防止服务器重连报timeout
void Socket::setReuseAddr(bool on);
// 支持多个进程连在同一个port
// linux 底层做调度
void Socket::setReusePort(bool on);
// SO_KEEPALIVE 的作用是让内核主动探测一条空闲的 TCP 连接对端是否还活着
// 比如对方内核断电/断网 这种失联情况, 在2h之后发出fin 探测是否还存活
void Socket::setKeepAlive(bool on);
```

Socket 类专门处理tcp 相关设置.

## Acceptor

Acceptor 实现服务器的socket创建 / bind / listen 等操作.

```cpp
Acceptor::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddr,
    bool reuseport
)
    : loop_(loop)
    , acceptSocket_(mymuduo::sockets::createNonblockingOrDie(AF_INET))
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(reuseport);
    acceptSocket_.bindAddress(listenAddr);
}
```

Acceptor 在构建时, 就创建服务端accept用的socket, 并且进行了绑定到相关端口.

## TcpServer

TcpServer 会绑定所有需要的服务, 我们依次累加功能, 当前我仅需Acceptor(EventLoop 提前预埋, 是空的):

```cpp
TcpServer::TcpServer(
    EventLoop* loop,
    const InetAddress& listenAddr,
    const std::string& nameArg,
    Option option
)
    : loop_(loop)
    , ipPort_(listenAddr.toIpPort())
    , name_(nameArg)
    , acceptor_(new Acceptor(loop, listenAddr, option=kReusePort))
{

}
```

可以看到, TcpServer 管理acceptor 的生命周期.

这里使用`new Acceptor` 而不是用栈对象, 原因是Acceptor 在头文件 不用`#include`, 可以直接使用 `class Acceptor;` 声明就好了

## 示例

        ./build/examples/InetAddress_test

        ./build/examples/TcpServer000_test

## 总结

以上完成基础用到的服务.
