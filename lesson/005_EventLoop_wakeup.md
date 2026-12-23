# EventLoop wakeup

Eventloop 开启loop 后, 发生一定事件的阻塞, 而有些任务会提交在给对应的EventLoop 中处理:

1. 先处理事件列表(如进行一些列的Channel callback)
2. 额外任务接下来一起处理
3. 下一个loop

我们希望任务可以及时处理, 所以添加eventfd 来做消息通知, 及时唤醒事件io 去处理.

## eventfd

```cpp
// @-EventLoop.h
class EventLoop : noncopyable {
public:
    ...
    using Functor = std::function<void()>;
    // 外部加入额外任务的生成者方法
    void queueInLoop(Functor cb);
    // 提供外部唤醒(发出eventfd 信号)
    void wakeup();

    void quit();

protected:
    ...
    // eventfd 从Poller -> Channel -> EventLoop 接收到读事件
    void handleRead();
    // loop 循环最后执行的额外任务
    void doPendingFunctors();

    // 唤醒阻塞的eventFd
    int wakeupFd_;
    std::unique_ptr<Channel> wakeupChannel_;
    // 表示当前loop 是否有需要执行的回调操作
    std::atomic_bool callingPendingFunctors_;
    // 存储loop 需要执行的所有的回调任务
    std::vector<Functor> pendingFunctors_;
    // 用来保护上面vector 的线程安全操作
    std::mutex mutex_;
}
```

EventLoop 增加wakeupFd_, 也就是eventfd socket 句柄. 使用Channel 包装该fd, 将该eventfd 注册到 Poller 中.

当接收到wakeup 时, 转到handleRead 中:

```cpp
// @-EventLoop.cpp
EventLoop::EventLoop()
    : looping_(false)
    , quit_(false)
    , callingPendingFunctors_(false)
    , poller_(Poller::newDefaultPoller(this))
    , wakeupFd_(mymuduo::sockets::createEventFd())
    , wakeupChannel_(new Channel(this, wakeupFd_))
{
    wakeupChannel_->setReadCallback([this](Timestamp t) {
        this->handleRead();
    });
    wakeupChannel_->enableReading();
}

void EventLoop::handleRead() {
    uint64_t one = 1;
    ssize_t n = read(wakeupFd_, &one, sizeof(one));
    if (n != sizeof(one)) {
        LOG_ERROR("EventLoop::handleRead() read %ld bytes instead of 8", n);
    }
}
void EventLoop::wakeup() {
    uint64_t one = 1;
    ssize_t n = write(wakeupFd_, &one, sizeof(one));
    if (n != sizeof(one)) {
        LOG_ERROR("EventLoop::wakeup() writes %ld bytes insteadof 8", n);
    }
}
EventLoop::~EventLoop() {
    // 从epoll 中去除所有消息, 并且直接从epoll 中去除该socket
    wakeupChannel_->disableAll();
    wakeupChanenl_->remove();
    close(wakeupFd_);
}
```

wakeup 负责提供发出wakeupFd_ 的消息 -> handleRead 接收到, 消费掉此次的动作. 没有其他逻辑, 重要的是, 这个一发一收, epoll_wait 的阻塞被激活一次. 既然激活, 就可以看是否被quit? 是否有额外任务需要处理:

```diff
// @-EventLoop.cpp
+void EventLoop::quit() {
+    quit_ = true;
+}
void EventLoop::loop() {
    ...
    while (!quit_) {
        activeChannels_.clear();
        pollReturnTime = poller_->poll(kPollTimeMs, &activeChannels_);
        for (Channel* channel : activeChannels_) {
            channel_->handleEvent(pollReturnTime_);
        }
+       doPendingFunctors();
    }
    ...
}
```

如果有额外任务那就去处理 `doPendingFunctors`, 生产额外任务和消费额外任务:

```cpp
void EventLoop::queueInLoop(Functor cb) {
    {
        std::unique_lock<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(std::move(cb));
    }
    if (callingPendingFunctors_) {
        wakeup();
    }
}
void EventLoop::doPendingFunctors() {
    std::vector<Functor> functors;
    callingPendingFunctors_ = true;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        functors.swap(pendingfunctors);
    }
    for (const Functor& functor : functors) {
        functor();
    }
    callingPendingFunctors_ = false;
}
```

`queueInLoop` 将数据填入后, 如果正在处理(callingPendingFunctors_), 为了及时处理该任务, 做一次wakeup 唤醒操作.

`doPendingFunctors` 中使用临时数组交换全部的额外队列, 不影响到原来的数组.

## 示例

无.
