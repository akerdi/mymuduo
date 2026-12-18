#pragma once

#include "noncopyable.h"

#include <memory>

class Channel;
class Poller;
class EventLoop : noncopyable {
public:
    EventLoop();
    ~EventLoop();

    // EventLoop => Poller方法
    void updateChannel(Channel* c);
    void removeChannel(Channel* c);
    bool hasChannel(Channel* c);

protected:

    std::unique_ptr<Poller> poller_;

};
