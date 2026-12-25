# One loop per thread

```
TcpServer - Acceptor            Acceptor::handleRead|-> newConnection   |std::shared_ptr<TcpConnection> onn
                                                    |-> removeConnection|connections_[connName]=conn
    EventLoop::loop     ->                          |                   |
                        |-> EpollPoller::poll       |                   |
                        |-> Channel::handleEvent    |                   |
                                    |-> readCallback                    |
    >>>>>>>> TcpConnection >>>>>>>>
T   {
H   EventLoop::loop     ->
R                       |-> EpollPoller::poll       |                   |
E                       |-> Channel::handleEvent    |                   |
A                                   |-> readCallback                    |
D   EventLoop::loop     ->
P                       |-> EpollPoller::poll       |                   |
O                       |-> Channel::handleEvent    |                   |
O                                   |-> readCallback                    |
L   }
```

上面可以看到, 第一个EventLoop 专门设计给Acceptor 接收用户连接, 连接成功后, 生成的TcpConnection 对象转交给线程池管理的其他EventLoop 管理.

## CurrentThread

先介绍获取当前线程pid 的方式:

```cpp
// @-CurrentThread.h
namespace CurrentThread {
    extern __thread int t_cachedTid;

    inline int tid() {
        if (__builtin_expect(t_cachedTid == 0, 0)) {
            cacheTid();
        }
        return t_cachedTid;
    }
    void cacheTid();
}
// @-CurrentThread.cpp
namespace CurrentThread {
    __thread int t_cachedTid = 0;
    void cacheTid() {
        if (t_cachedTid == 0) {
            t_cachedTid = static_cast<pid_t>(sysCall(SYS_gettid));
        }
    }
}
```

`__thread` 指 thread local, 也就是该值在每个线程中有各自独立实例, 互不干扰.

外部调用 CurrentThread::tid 获取到的pid_t 在__builtin_expect(惰性初始化)判别下, 快速返回当前threadId.

`cacheTid` 中有sysCall, 这就会发出一次内核调度, 需要使用inline 和惰性初始化 来快速返回.

> __builtin_expect(expr, expected) 惰性初始化, GCC 分支预测提示 \
上面指 `t_cachedTid==0` 这个条件大概率是假(0), 即'大概率已经缓存过了', \
编译器把热路径(已缓存,直接返回)放在指令流的前面, 执行流水线不被打断.

## EventLoopv2

之前我们的EventLoop 实现了基础部分. EventLoopv2 增加了归属于多线程的实例, 执行时, 核心方法是 `void(*runInLoop)(Functor)`, 当由外部线程操作而不是本线程操作时, 将回调方法提交给队列, 并且执行一次wakeup(非本线程时, wakeup, 及时处理)

```cpp
// @-EventLoop.cpp
// __thread - thread local, 代表每个线程都独立有一个 EventLoop* 对象在
__thread EventLoop* t_loopInThisThread = nullptr;
EventLoopv2::EventLoopv2()
    : EventLoop()
    , threadId_(CurrentThread::tid())
{
    // t_loopInThisThread 为线程唯一, 所以如果存在, 则以为有fatal 发生
    if (t_loopInThisThread) {
        LOG_FATAL("Another EventLoopv2 %p exists in this thread %d", t_loopInThisThread, threadId_);
    } else {
        t_loopInThisThread = this;
    }
}
EventLoopv2::~EventLoopv2() {
    t_loopInThisThread = NULL;
}
void EventLoopv2::runInLoop(Functor cb) {
    if (isInLoopThread()) {
        cb();
    } else {
        queueInLoop(cb);
    }
}
void EventLoopv2::queueInLoop(Functor cb) {
    {
        std::unique_lock<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(std::move(cb));
    }

    if (callingPendingFunctors_
        // 不在当前线程中时 -> 执行wakeup
        || !isInLoopThread()

    ) {
        wakeup();
    }
}
```

以上通过想EventLoopv2 调用runInLoop, 来达到向每一个轮询末尾加入, 比如TcpServerv4 中多个方法需要 通过找到原来线程去执行方法, 这里一并实现之后实现的EventLoopThreadPool 类:

## TcpServerv4

1. 实现EventLoopv2 中的 runInLoop - 方法调用是在对应线程中
2. EventLoopThreadPool 的创建及初始化

```cpp
// @-TcpServerv4.h
class EventLoopThreadPool;
class TcpServerv4 : public TcpServerv3 {
public:
    TcpServerv4(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    );
    virtual ~TcpServerv4();

    void setThreadNum(int numThreads);
    void start() override;

    void setThreadInitCallback(const ThreadInitCallback& cb) { threadInitCallback_ = cb; }

    void newConnection(int sockfd, const InetAddress& peerAddr) override;
    void removeConnection(const TcpConnectionPtr& conn) override;
    void removeConnectionInLoop(const TcpConnectionPtr& conn) override;

protected:

    // 计算Connection 个数
    int nextConnId_;

    ThreadInitCallback threadInitCallback_;
    // one loop per thread
    std::shared_ptr<EventLoopThreadPool> threadPool_;

};
```

`nextConnId` 目前是用于给TcpConnection 计算个数并且为其命名. `threadPool_` 就是本次需要加入的多线程管理者, 对应 [TinyWebServer-webserver002.h](https://github.com/akerdi/tinywebserver/blob/tinyserver/tinyserver/webserver002/webserver002.h) 中的 `m_pool` 也是使用server 去管理这个线程池.

一开始设置线程数量, start 之后, 就会创建对应数量的线程:

```cpp
// @-TcpServerv4.cpp
void TcpServerv4::setThreadNum(int numThreads) {
    threadPool_->setThreadNum(numThreads);
}
void TcpServerv4::start() {
    if (started_++ == 0) {
        threadPool_->start(threadInitCallback_);
        loop_->runInLoop([this]() {
            acceptor_->listen();
        });
    }
}
```

TcpServerv4 修改了newConnection 方法来round robin 方式, 选择对应的EventLoop, TcpConnection 根据传入的ioLoop 和sockfd 对应到 TcpConnection 管理的Channel 和Poller 在传入的EventLoop 中联系起来:

```cpp
void TcpServerv4::newConnection(int sockfd, const InetAddress& peerAddr) {
    sockaddr_in local;
    memset(&local, 0, sizeof(local));
    socklen_t addrlen = sizeof(local);
    if (getsockname(sockfd, (sockaddr*)&local, &addrlen) < 0) {
        LOG_ERROR("sockets::getLocalAddr");
    }
    InetAddress localAddr(local);

   EventLoop* ioLoop = threadPool_->getNextLoop();

    std::string connName = getNextConnctionName();
    LOG_INFO("TcpServer::newConnection [%s] - new connection [%s] from %s",
        name_.c_str(), connName.c_str(), peerAddr.toIpPort().c_str());

    TcpConnectionPtr conn(new TcpConnection(
        ioLoop,
        connName,
        sockfd,
        localAddr,
        peerAddr
    ));
    connections_[connName] = conn;
    conn->setConnectionCallback(connectionCallback_);
    conn->setMessageCallback(messageCallback_);
    conn->setCloseCallback([this](const TcpConnectionPtr& connPtr){
        this->removeConnection(connPtr);
    });
    ioLoop->runInLoop([conn]() {
        conn->connectEstablished();
    });
}
```

round robin 选取`ioLoop`, `new TcpConnection` 传入的 `ioLoop` 会传到给属性channel_中, 最后 `ioLoop->runInLoop([conn]() { conn->connectEstablished(); })` connectEstablished 中执行的 `channel_->enableReading()` 将执行EventLoop::updateChannel.

我们知道EventLoop 本身管理着EpollPoller 的poller_ 对象, 所以新的TcpConnection 对象的事件就被挂到选取的`ioLoop` 及所对应的线程中去了.

```
[主线程 / mainLoop]
    |
    | Acceptor::handleRead() 接受连接, 得到sockfd
TcpServerv4::newConnection(sockfd)
    |
    |- 1. 从线程池选一个 ioLoop(目标EventLoop)
    |- 2. new TcpConnection(ioLoop, sockfd)
    |       |- socket_ = new Socket(sockfd) // 持有 fd
    |       |_ channel_ = new Channel(ioLoop, sockfd) // 绑定 fd 与 ioLoop
    |_ 3. ioLoop->runInLoop(conn->connectEstablished)
            |
            |(跨线程: mainLoop 不是 ioLoop 所在线程)
    ioLoop->queueInLoop(callback)
            |- 将callback 放入 pendingFunctors_ 队列
            |_wakeup() -> 写eventfd -> 唤醒 ioLoop 的epoll_wait
                |
            [ioLoop 所在线程]
            doPendingFunctors() 执行callback
                |
            TcpConnection::connectEstablished()
                |- channel_->tie(shared_from_this())
                |_ channel_->enableReading()
                    |
                Channel::update()
                    |
                ioLoop->updateChannel(channel)
                    |
                ioLoop - poller_(EpollPoller - epoll) 开始监听sockfd 的读事件
```

`new TcpConnection` 传入 ioLoop 和socket 时, sockfd 已经 "名义上" 属于`ioLoop` 了, 但还没有被 `ioLoop` 的Poller 真正监听.

newConnection 运行在 mainLoop 线程(Acceptor 所在线程), 而 ioLoop 是另一个线程. 直接操作 ioLoop 的Poller 会有线程安全问题, 因此调用: `ioLoop->runInLoop(std::bind(&TcpConnection::connectEstablished, conn))`.

override 的TcpServerv4::[removeConnection|removeConnectionInLoop|~TcpServerv4] 也是将任务提交到对应线程中:

```cpp
void TcpServerv4::removeConnection(const TcpConnectionPtr& connPtr) {
    loop_->runInLoop([this, connPtr]() {
        this->removeConnectionInLoop(connPtr);
    });
}
void TcpServerv4::removeConnectionInLoop(const TcpConnectionPtr& connPtr) {
    LOG_INFO("TcpServerv3::removeConnectionInLoop [%s] - connection %s \n", name_.c_str(), connPtr->name().c_str());
    connections_.erase(connPtr->name());

    EventLoop* ioLoop = connPtr->getLoop();
    ioLoop->queueInLoop([connPtr]() {
        connPtr->connectDestroyed();
    });
}
TcpServerv4::~TcpServerv4() {
    for (auto& item : connections_) {
        TcpConnectionPtr conn(item.second);
        item.second.reset();
        conn->getLoop()->runInLoop([conn]() {
            conn->connectDestroyed();
        });
    }
}
```


## 测试

        ./build/examples/ConnectionReadAndCloseWithRW_test # 调用 testv4()

```log
[INFO]2026/12/25 12:56:06 : func=updateChannel => fd=4 events=3 index=-1
[DEBUG]2026/12/25 12:56:06 : EventLoopv2 created 0x7fffffffd5a0 in thread 26368
[INFO]2026/12/25 12:56:06 : func=updateChannel => fd=7 events=3 index=-1
[DEBUG]2026/12/25 12:56:06 : EventLoopv2 created 0x7ffff77fec80 in thread 26373
[INFO]2026/12/25 12:56:06 : EventLoop 0x7ffff77fec80 start looping.
[INFO]2026/12/25 12:56:06 : func=poll => fd total count: 1
[INFO]2026/12/25 12:56:06 : func=updateChannel => fd=9 events=3 index=-1
[DEBUG]2026/12/25 12:56:06 : EventLoopv2 created 0x7ffff6ffdc80 in thread 26374
[INFO]2026/12/25 12:56:06 : EventLoop 0x7ffff6ffdc80 start looping.
[INFO]2026/12/25 12:56:06 : func=poll => fd total count: 1
[INFO]2026/12/25 12:56:06 : func=updateChannel => fd=11 events=3 index=-1
[DEBUG]2026/12/25 12:56:06 : EventLoopv2 created 0x7ffff67fcc80 in thread 26375
[INFO]2026/12/25 12:56:06 : EventLoop 0x7ffff67fcc80 start looping.
[INFO]2026/12/25 12:56:06 : func=poll => fd total count: 1[INFO]
2026/12/25 12:56:06 : func=updateChannel => fd=5 events=3 index=-1
[INFO]2026/12/25 12:56:06 : server start on port: 18000
[INFO]2026/12/25 12:56:06 : EventLoop 0x7fffffffd5a0 start looping.
[INFO]2026/12/25 12:56:06 : func=poll => fd total count: 2
```
