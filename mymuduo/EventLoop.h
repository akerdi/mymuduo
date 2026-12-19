#pragma once

#include "noncopyable.h"
#include "Timestamp.h"

#include <memory>
#include <atomic>
#include <vector>

class Channel;
class Poller;
class EventLoop : noncopyable {
public:
    EventLoop();
    ~EventLoop();

    void loop();

    // EventLoop => Poller方法
    void updateChannel(Channel* c);
    void removeChannel(Channel* c);
    bool hasChannel(Channel* c);

protected:

    using ChannelList = std::vector<Channel*>;

    std::unique_ptr<Poller> poller_;
    Timestamp pollReturnTime_;

    ChannelList activeChannels_;

    // 当前在looping 和是否退出标志
    std::atomic_bool looping_, quit_;

};
