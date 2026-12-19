# Loop And Accept

本章讲解EventLoop::loop 中任务的流转.

EventLoop::loop 当前作为唯一的main loop(后面章节会讲到one loop per thread, 前面章节以单线程为主, 降低学习难度曲线):

```diff
class EventLoop : noncopyable {
    ...
protected:
+   using ChannelList = std::vector<Channel*>;

+   // 记录每一轮poll 返回时间
+   Timestamp pollReturnTime_;
+   // 扩容数组发到Poller::poll 填充当前的活跃事件列表
+   ChannelList activeChannels_;
+   // atomic 的looping_和quit_
+   std::atomic_bool looping_, quit_;
};
```
```cpp
void EventLoop::loop() {
    looping_ = true;
    quit_ = false;

    while (!quit_) {
        activeChannels_.clear();
        pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
        for (Channel* channel : activeChannels_) {
            channel->handleEvent(pollReturnTime_);
        }
    }
    looping_ = false;
}
```

loop 任务就是
+ 开启while 循环, 判断是否 quit_(atomic)
    - 调度Poller的poll函数做 epoll_wait 阻塞
    - 获取结果回填到EventLoop管理的 activeChannels_ 管理数组中(vector<Channel*>)
    - 调度返回的Channel 依次执行 handleEvent

## Poller::poll

```cpp
Timestamp EpollPoller::poll(int timeout, ChannelList* activeChanels) {
    int numEvents = epoll_wait(epollfd_, events_.data(), static_cast<int>(events_.size()), timeout);
    int saveErrno = errno;
    Timestamp now(Timestamp::now());
    if (numEvents > 0) {
        for (int i = 0; i < numEvents; i++) {
            Channel* channel = static_cast<Channel*>(events_[i].data.ptr);
            channel->set_revents(events_[i].events);
            activeChannels->push_back(channel);
        }
        if (numEvents == events_.size()) {
            events_.resize(events_.size() * 2);
        }
    } else if (numEvents == 0) {
        LOG_DEBUG("%s epoll_wait timeout!", __FUNCTION__);
    } else {
        if (saveErrno != EINTR) {
            errno = saveErrno;
            LOG_ERROR("EpollPoller::poll() error(%d)!", errno);
        }
    }
    return now;
}
```

1. EventLoop::loop 提供while 循环
2. loop 中调用 Poller::poll 执行epoll_wait, 将所属的events_ 转换为Channel* 返回EventLoop::loop
3. loop 中分发业务到Channel::handleEvent

以上为典型的解耦设计.

## 流程

TcpServerv2 -> start -> Acceptor::listen(socket.listen; channel.enableReading) -> 开启监听, 同时注册到epoll 的SPOLLIN 事件

EventLoop -> loop -> Poll::poll 获取到activeChannels -> EventLoop 业务层分发Channel::handleEvent -> Acceptor::handleRead -> Socket::accept 客户端连接成功.

![loop_and_accept](../.assets/loop_and_accept.png)

        ./build/examples/LoopAndAccept_test

```log
[INFO]2026/12/19 10:12:51 : func=updateChannel => fd=4 events=3 index=-1
[INFO]2026/12/19 10:12:51 : server start on port: 18000
[INFO]2026/12/19 10:12:51 : EventLoop 0x7fffffffd690 start looping.
[INFO]2026/12/19 10:12:51 : func=poll => fd total count: 1
[INFO]2026/12/19 10:12:53 : 1 events happended
[INFO]2026/12/19 10:12:53 : channel handleEvent revent: 1
[INFO]2026/12/19 10:12:53 : func=poll => fd total count: 1
[DEBUG]2026/12/19 10:13:03 : poll epoll_wait timeout!
[INFO]2026/12/19 10:13:03 : func=poll => fd total count: 1
```
