# Listen

本章实现服务端socket 的listen 接口, 并且支持基础的Accept 功能.

Listen 启动, 意味着服务器正式启动被调用`server.start`, 而accept 则是调用`loop.loop()` 实现:

```cpp
EventLoop loop;
TcpServer server(&loop, ...);

server.start();
loop.loop();
```

要完成下方的listen 和accept, 需要先实现EpollPoller, 也就是epoll 事件封装类, 也可以跳过这张直接跳转至对应实现:

[Listen](#listen)

## Poller And EpollPoller

Poller 是EpollPoller 的父类, 封装Poll 和Epoll 通用组件:

```cpp
class Poller : noncopyable {
public:
    using ChannelList = std::vector<Channel*>;

    Poller(EventLoop* loop);
    virtual ~Poller() {};

    virtual Timestamp poll(int timeoutMs, ChannelList* activeChanels) = 0;
    virtual void updateChannel(Channel* channel) = 0;
    virtual void removeChannel(Channel* channel) = 0;

    bool hasChannel(Channel* channel) const {
        auto it = channels_.find(channel->fd());
        if (it != channels_.end() && channel == it->second) return true;
        return false;
    };
    // 工厂函数生成对应Poller 实例
    static Poller* newDefaultPoller(EventLoop* loop);
protected:
    using ChannelMap = std::unordered_map<int, Channel*>;
    // 当前Poll管理的所有Channel指针
    ChannelMap channels_;
```

Poller 作为纯虚类, 声明 poll / updateChannel / removeChannel 要求子类一定要实现.

静态函数 `static Poller* (*newDefaultPoller)(EventLoop*)` 在DefaultPoller.cpp 中实现, 是典型的工厂实现方法, 其内部根据不同的配置生成对应的示例.

### EpollPoller

EpollPoller is-a 继承于 Poller(public), 这个类主要实现纯虚类的 纯虚函数声明, 当前我们用不到poll, 主要展示updateChannel 和removeChannel 函数:

```cpp
void EpollPoller::updateChannel(Channel* channel) {
    const auto index = channel->index();
    if (index == Channel::kNew || index == Channel::kDeleted) {
        if (index == Channel::kNew) {
            int fd = channel->fd();
            channels_[fd] = channel;
        }
        channel->set_index(Channel::kAdded);
        update(EPOLL_CTL_ADD, channel);
    } else {
        int fd = channel->fd();
        if (channel->isNoneEvent()) {
            update(EPOLL_CTL_DEL, channel);
            channel->set_index(Channel::kDeleted);
        } else {
            update(EPOLL_CTL_MOD, channel);
        }
    }
}
void EpollPoller::removeChannel(Channel* channel) {
    int fd = channel->fd();
    channels_.erase(fd);

    LOG_INFO("func=%s => fd=%d\n", __FUNCTION__, fd);

    int index = channel->index();
    if (index == Channel::kAdded) {
        update(EPOLL_CTL_DEL, channel);
    }
    channel->set_index(Channel::kNew);
}
```

+ 更新
    + Channel 为[初始|已删除]状态(kNew)
        - 记录在channels_ Map中
        - EPOLL_CTL_ADD 增加channel 中的event 事件
        - Channel 更新为 kAdded 状态
    + Channel 为[已加入]状态(kAdded)
        - 当event 为空的, 执行EPOLL_CTL_DEL 操作, Channel 更新为kDeleted 状态
        - 当event 值正常, 执行EPOLL_CTL_MOD 修改为channel 中的event 事件
+ 删除
    - 从channels_ Map 中删除
    - 执行EPOLL_CTL_DEL 中删除该channel
    - Channel 更新为 kNew 状态

## TcpServerv2

TcpServerv2 is-a 继承于 TcpServer, 提供 `void(*TcpServerv2::start)()` 用于启动listen:

```cpp
void TcpServerv2::start() {
    if (started_++ == 0) {
        TcpServer::acceptor_->listen();
    }
}
```

- started_ 为atomic 声明变量, 所以他只走一次, 第二次就该是 非0
- 这里直接acceptor_->listen(), 暂时不管多线程 - 目前上下文都是同一个线程, 简化学习(多线程那一章时会补全这块逻辑)

## Listen

示例可以查看 ./build/examples/Listen_test

为了防止启动后, 主线程直接终止, 所以示例和上一个示例一样, 卡住主线程做循环处理.


