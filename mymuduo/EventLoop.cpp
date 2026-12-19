#include "EventLoop.h"
#include "Channel.h"
#include "Poller.h"
#include "Logger.h"

const int kPollTimeMs = 10000;

EventLoop::EventLoop()
    : poller_(Poller::newDefaultPoller(this))
{

}

EventLoop::~EventLoop() {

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
    }
    LOG_INFO("EventLoop %p stop looping.", this);
    looping_ = false;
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
