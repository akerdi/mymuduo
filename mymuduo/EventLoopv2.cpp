#include "EventLoopv2.h"
#include "Logger.h"

__thread EventLoop* t_loopInThisThread = nullptr;

EventLoopv2::EventLoopv2()
    : EventLoop()
    , threadId_(CurrentThread::tid())
{
    LOG_DEBUG("EventLoopv2 created %p in thread %d", this, threadId_);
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
    // 不在当前线程中时 -> 执行wakeup
    // 当前已经在执行 doPendingFunctors 期间 -> 执行wakeup
    // 上面都是为了在下次补充一次运行确保附加任务及时处理
    if (callingPendingFunctors_
        || !isInLoopThread()
    ) {
        wakeup();
    }
}
