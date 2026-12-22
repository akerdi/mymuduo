# Client Read And Close

上一章我们已经开启单线程的EventLoop::loop, 并且支持accept 接收客户的连接的. 本章开始实现TcpConnection 表示客户端连接的管理, 实现客户端读 已经关闭的闭环.

本章读的内容直接保存在string 中(简化学习成本), 然后控制台中输出.

## 测试程序

本章开始的测试程序将完成完整的读和写形式的Echo 服务器, 示例如:

```cpp
// @-005-ConnecteAndClose.cpp
class EchoServer {
private:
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
EventLoop loop;
InetAddress address(18000);
EchoServer server(&loop, address, "tcpServer");
server.start();

LOG_INFO("server start on port: %d", 18000);

loop.loop();
```
以上的操作将会延续到后面的多线程, 总体使用案例就是如此, 执行日志:

```log
[DEBUG]2026/12/22 11:46:38 : poll epoll_wait timeout!
[INFO]2026/12/22 11:46:38 : func=poll => fd total count: 1
[DEBUG]2026/12/22 11:46:48 : poll epoll_wait timeout!
[INFO]2026/12/22 11:46:48 : func=poll => fd total count: 1
[INFO]2026/12/22 11:46:54 : 1 events happended
[INFO]2026/12/22 11:46:54 : channel handleEvent revent: 1
[INFO]2026/12/22 11:46:59 : TcpServer::newConnection [tcpServer] - new connection [tcpServer127.0.0.1:18000] from 127.0.0.1:51764
[INFO]2026/12/22 11:46:59 : func=updateChannel => fd=5 events=3 index=-1
[INFO]2026/12/22 11:46:59 : onConnection new connection
[INFO]2026/12/22 11:46:59 : Connection UP: 127.0.0.1:51764
[INFO]2026/12/22 11:46:59 : func=poll => fd total count: 2
[INFO]2026/12/22 11:47:02 : 1 events happended
[INFO]2026/12/22 11:47:02 : channel handleEvent revent: 1
[INFO]2026/12/22 11:47:02 : handleRead - receive message: abc


[INFO]2026/12/22 11:47:02 : TcpConnection::send success
[INFO]2026/12/22 11:47:02 : func=poll => fd total count: 2
[INFO]2026/12/22 11:47:02 : 1 events happended
[INFO]2026/12/22 11:47:02 : channel handleEvent revent: 17
[INFO]2026/12/22 11:47:02 : handleClose fd=5 state=3
[INFO]2026/12/22 11:47:02 : func=updateChannel => fd=5 events=0 index=1
[INFO]2026/12/22 11:47:02 : onConnection connect shutdown!
[INFO]2026/12/22 11:47:02 : TcpServerv3::removeConnectionInLoop [tcpServer] - connection tcpServer127.0.0.1:18000

[INFO]2026/12/22 11:47:02 : func=removeChannel => fd=5

[INFO]2026/12/22 11:47:02 : TcpConnection::dtor[tcpServer127.0.0.1:18000] at fd=5 state=0

[INFO]2026/12/22 11:47:02 : Channel(5) dtor...
[INFO]2026/12/22 11:47:02 : Socket(5) dtor...
[INFO]2026/12/22 11:47:02 : func=poll => fd total count: 1
```

## TcpServerv3::newConnection

当Acceptor 的读事件-> 客户端连接事件, 安排TcpConnection 管理此次连接

```cpp
void TcpServerv3::newConnection(int sockfd, const InetAddress& peerAddr) {
    sockaddr_in local;
    memset(&local, 0, sizeof(local));
    socklen_t addrlen = sizeof(local);
    // 根据 sockfd 判别是否经过bind, 确保 peerAddr 连接的是正确的
    if (getsockname(sockfd, (sockaddr*)&local, &addr) < 0) {
        LOG_ERROR("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

    TcpConnectionPtr conn(new TcpConnection(
        loop_,
        connName,
        sockfd,
        localAddr,
        peerAddr
    ));
    // 往容器放一份shared_ptr, 保证TcpConnection 的生命周期
    connections_[connName] = conn;
    ...
    conn->connectEstablished();
}
```

> 这里新的连接过来方法是核心的几个知识点之一. 当前为了简单, 使其在单线程中.

conn->connectEstablished 的任务是:

1. TcpConnection 正式切换状态为kConnected
2. 将TcpConnection 的shared_ptr 分享成weak_ptr 给自身属性 channel_ 进行观察
3. 更新epoll 事件增加当前为读写事件
4. 回调已连接通知

```cpp
void TcpConnection::connectEstablished() {
    setState(kConnected);
    channel_->tie(shared_from_this());
    channel_->enableReading();
    if (connectionCallback_) connectionCallback_(shared_from_this());
}
```

## TcpConnection

TcpServer::Acceptor 将新的连接在 TcpServerv3::newConnection 中转交 TcpConnection 管理, TcpConnection 会管理与其对应的 Socket 对象 和 Channel 通道对象:


```cpp
class TcpConnection : noncopyable, public std::enable_shared_from_this<TcpConnection> {
    ...
private:
    // 所属在哪个 loop_中
    EventLoop* loop_;
    // 网络连接状态
    std::atomic_int state_;
    bool reading_;

    std::unique_ptr<Socket> socket_;
    std::unique_ptr<Channel> channel_;

    // 收到的reading / writing 数据
    std::string inputBuffer_, outputBuffer_;
};
```

当前使用简单的std::string 来模拟接收到的数据和将要发送的数据.

当接收到数据时:
1. EventLoop 从Poller 中拿到读取事件, 转发给Channel
2. Channel 识别到实际事件 (revents_ & EPOLLIN) 回调给上层
3. TcpConnection 执行handleRead 解析读取的内容

当前为了简单, 假装一次就读完整, 然后往回调传输数据, 就到了外部的MessageCallback.

### TcpConnection::handleRead

当前的handleRead 是临时精简过的实现, 如:

```cpp
void TcpConnection::handleRead(Timestamp receiveTime) {
    char buf[1024] = {0};
    ssize_t buf_len = sizeof(buf);
    ssize_t n = ::read(channel_->fd(), buf, buf_len);
    if (n > 0) {
        inputBuffer_ = buf;
        LOG_INFO("%s - receive message: %s \n", __FUNCTION__, inputBuffer_.c_str());
        messageCallback_(shared_from_this(), inputBuffer_, receiveTime);
    } else if (n == 0) {
        // 说明对端关闭
        handleClose();
    } else {
        LOG_ERROR("TcpConnection::handleRead");
    }
}
```

当read 返回0时, 说明1)客户端主动断开; 2)服务端执行了shutdown 该连接后, 客户端方也断开, 此时read 也返回 n==0 的状态.

### TcpConnection::handleClose

测试代码中执行send 操作后, 立即执行`shutdown`:

```cpp
void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        setState(kDisconnecting);
        if (!channel_->isWriting()) {
            socket_->shutdownWrite();
        }
    }
}
// TcpConnection::handleRead
void TcpConnection::handleClose() {
    setState(kDisconnected);
    channel_->disableAll();

    TcpConnectionPtr connPtr(shared_from_this());
    if (connectionCallback_) connectionCallback_(connPtr);
    if (closeCallback_) closeCallback_(connPtr);
}
```

1. 调用方执行shutdown
2. 设置TcpConnecion状态为 kDisconnecting 并且命令Socket 对象执行 shutdown
3. 服务端向客户端断开, 客户端向服务端挥手 - epoll_wait 接收到 EPOLLIN 事件
4. EPOLLIN 在TcpConnection::handleRead 读到 n==0 执行 handleClose
5. 执行关闭 - TcpConnection::handleClose
    - 1. 设置状态为 kDisconnected
    - 2. channel_ 清除所有epoll 事件
    - 3. shared_ptr 自己, 作用域中自身计数器+1
    - 4. 执行回调
6. TcpConnection::handleClose 回调给 TcpServerv3::removeConnection
    - 1. 删除容器对象
    - 2. 删除epoll 事件
7. 出作用域 - TcpConnection 生命周期死亡
    - 所管理的Channel / Socket 对象相继死亡


## 测试

        ./build/examples/ClientReadAndClose_test

![ConnectionAndCloseWithRW](../.assets/ConnectionAndCloseWithRW.png)
