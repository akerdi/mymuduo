# Basic2

上一章节涉及 InetAddress / Socket / Acceptor 等基础类

这章节还有点琐碎的类需要拉通, 比如 Timestamp / Logger / Channel.

## Timestamp

管理事件类, 提供时间操作函数.

## Logger

简单的stdout 打印函数.

## Channel

本章重点.

Channel 是一个通道类, 用于往来传输管理类:

1. 管理 fd 期望发生事件传递给下一层的Poller层(通过EventLoop);
2. 管理 fd 在Poller层发生的事件往回传输

```cpp
class Channel : noncopyable {
private:
    EventLoop* loop_;
    const int fd_;
    // 关心的事件
    int events_;
    // 实际发生的事件记录
    int revents_;
    // Channel 生命状态记录
    Index index_;

    // 用来观察绑定对象是否还存在
    std::weak_ptr<void> tie_;
    bool tied_;
};
```

Channel 就是管理fd_ 需求通道和结果通道, 这里的tie_ 变量, 用于存储父类的引用: 当连接成功后, 父类(TcpConnection) 将shared_ptr 以weak_ptr 的形式存储在这, 用于handleEvent 的操作中:

`handleEvent` 通过weak_ptr.lock 拿到shared_ptr, 如果对象还在则会**至少**延长生命到本作用域结束.

```cpp
void Channel::handleEvent(Timestamp receiveTime) {
    // 如果绑定过**拥有者**
    // 把**拥有者**的引用计数+1
    // 至少保持到当前作用域结束一直能使用**拥有者**
    if (tied_) {
        std::shared_ptr<void> guard = tie_.lock();
        if (guard) {
            handleEventWithGuard(receiveTime);
        }
    } else {
        handleEventWithGuard(receiveTime);
    }
}
```

可以看到, 当前没有绑定过, 则直接执行 - 调用方可能不需要后续回调等需求; 绑定过, 则通过 lock 拿到shared_ptr, 得到局部作用域的引用计数+1 使用条件.

## Acceptor & Socket

当前仍然为Basic 任务, 我们补充了 Socket 的listen / accept 以及 Acceptor 的回到操作:

```cpp
// - @Acceptor.cpp
Acceptor::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddr,
    bool reuseport
)
    : loop_(loop)
    , acceptSocket_(mymuduo::sockets::createNonblockingOrDie(AF_INET))
+   , acceptChannel_(loop, acceptSocket_.fd())
    , listenning_(false)
{
    acceptSocket_.setReuseAddr(true);
    acceptSocket_.setReusePort(reuseport);
    acceptSocket_.bindAddress(listenAddr);

+   acceptChannel_.setReadCallback([&](Timestamp t) {
+       this->handleRead();
+   });
}
void Acceptor::handleRead() {
    InetAddress peerAddr;
    int connfd = acceptSocket_.accept(&peerAddr);
    if (connfd >= 0) {
        if (newConnectionCallback_) {
            newConnectionCallback_(connfd, peerAddr);
        } else {
            close(connfd);
        }
    } else {
        LOG_ERROR("%s:%s:%d accept error: %d\n", __FILE__, __FUNCTION__, __LINE__, errno);
        if (errno == EMFILE) {
            LOG_ERROR("%s:%s:%d accept reached limit \n", __FILE__, __FUNCTION__, __LINE__);
        }
    }
}
```

相当于Acceptor 在构建时, 同时构建了对应的Channel 通道, 并且设置了Channel 的read 回调 - 当有人连接过来后, 就会调用 `void (*Acceptor::handleRead)()` 方法进行accept.


## 示例

由于当前 服务端socket 创建时使用`SOCK_NONBLOCK` 为非阻塞, 示例使用sleep 模拟了阻塞防止 CPU 消耗过快.

        ./build/examples/Basic2_test

```log
[INFO]2026/12/17 20:41:27 : server listenning on port: 18000
[INFO]2026/12/17 20:41:32 : client access: 4
```

![basic2](../.assets/basic2.png)

目前我们出场的主要的类, 有TcpServer / EventLoop / Acceptor.

1. EventLoop 提供while 循环的loop 操作
2. 每次loop 时, 走Poller 的epoll_wait 功能代码
3. Poller 执行epoll_wait, 得到的事件列表转化为Channel 活跃通道列表返回给EventLoop
4. 接着在Eventloop 中, channel 依次执行 `handleEvent` 操作, 发出各自callback到上层.

下一章节中, 我们会搞定EventLoop 执行loop 操作, 添加Poller 增加事件处理方案, 最终完成main loop 的accept 操作.
