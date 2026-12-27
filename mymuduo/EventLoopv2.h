#pragma once

#include "EventLoop.h"
#include "CurrentThread.h"

class EventLoopv2 : public EventLoop {
public:
    EventLoopv2();
    ~EventLoopv2();

    // 在当前loop 中执行cb
    void runInLoop(Functor cb) override;
    void queueInLoop(Functor cb) override;

    bool isInLoopThread() const override { return threadId_ == CurrentThread::tid(); }

protected:

    const pid_t threadId_;

};

