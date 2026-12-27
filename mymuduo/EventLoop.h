#pragma once

#include "noncopyable.h"
#include "Timestamp.h"

#include <memory>
#include <atomic>
#include <vector>
#include <mutex>
#include <functional>

class Channel;
class Poller;
class EventLoop : noncopyable {
public:
    using Functor = std::function<void()>;

    EventLoop();
    virtual ~EventLoop();

    void loop();

    void quit();

    Timestamp pollReturnTime() const { return pollReturnTime_; }
    virtual bool isInLoopThread() const { return true; }
    virtual void runInLoop(Functor cb) {};
    // 外部加入额外任务的生成者方法
    virtual void queueInLoop(Functor cb);
    void wakeup();

    // EventLoop => Poller方法
    void updateChannel(Channel* c);
    void removeChannel(Channel* c);
    bool hasChannel(Channel* c);

protected:

    using ChannelList = std::vector<Channel*>;

    void handleRead();
    void doPendingFunctors();


    std::unique_ptr<Poller> poller_;
    Timestamp pollReturnTime_;

    // loop 过程中保存活跃的Channel 数组
    ChannelList activeChannels_;

    // 唤醒阻塞的eventFd
    int wakeupFd_;
    std::unique_ptr<Channel> wakeupChannel_;
    // 表示当前loop 是否有需要执行的回调操作
    std::atomic_bool callingPendingFunctors_;
    // 存储loop 需要执行的所有的回调任务
    std::vector<Functor> pendingFunctors_;
    // 用来保护上面vector 的线程安全操作
    std::mutex mutex_;

    // 当前在looping 和是否退出标志
    std::atomic_bool looping_, quit_;

};
