#include "EventLoop.h"
#include "Channel.h"
#include "Poller.h"
#include "Logger.h"
#include "SocketsOps.h"

#include <unistd.h>

const int kPollTimeMs = 10000;

__thread EventLoop* t_loopInThisThread = nullptr;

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

EventLoop::~EventLoop() {
    wakeupChannel_->disableAll();
    wakeupChannel_->remove();
    close(wakeupFd_);
    t_loopInThisThread = NULL;
}

void EventLoop::loop() {
    looping_ = true;
    quit_ = false;
    LOG_INFO("EventLoop %p start looping.", this);

    while (!quit_) {
        activeChannels_.clear();
        pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
        for (Channel* channel : activeChannels_) {
            channel->handleEvent(pollReturnTime_);
        }
        // 上面事件处理完毕后, 处理附加任务列表
        doPendingFunctors();
    }
    LOG_INFO("EventLoop %p stop looping.", this);
    looping_ = false;
}

void EventLoop::quit() {
    quit_ = true;
}

void EventLoop::queueInLoop(Functor cb) {
    {
        std::unique_lock<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(std::move(cb));
    }
    // 不在当前线程中时 -> 执行wakeup
    // 当前已经在执行 doPendingFunctors 期间 -> 执行wakeup
    // 上面都是为了在下次补充一次运行确保附加任务及时处理
    if (callingPendingFunctors_) {
        wakeup();
    }
}

void EventLoop::handleRead() {
    uint64_t one = 1;
    ssize_t n = read(wakeupFd_, &one, sizeof(one));
    if (n != sizeof(one)) {
        LOG_ERROR("EventLoop::handleRead() reads %ld bytes instead of 8", n);
    }
}

void EventLoop::wakeup() {
    uint64_t one = 1;
    ssize_t n = write(wakeupFd_, &one, sizeof(one));
    if (n != sizeof(one)) {
        LOG_ERROR("EventLoop::wakeup() writes %lu bytes insteadof 8", n);
    }
}

void EventLoop::updateChannel(Channel* c) {
    poller_->updateChannel(c);
}
void EventLoop::removeChannel(Channel* c) {
    poller_->removeChannel(c);
}
bool EventLoop::hasChannel(Channel* c) {
    return poller_->hasChannel(c);
}

void EventLoop::doPendingFunctors() {
    std::vector<Functor> functors;
    callingPendingFunctors_ = true;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        functors.swap(pendingFunctors_);
    }
    for (const Functor& functor : functors) {
        functor();
    }
    callingPendingFunctors_ = true;

}

