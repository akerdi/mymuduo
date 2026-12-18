#include "EventLoop.h"
#include "Channel.h"
#include "Poller.h"


EventLoop::EventLoop()
    : poller_(Poller::newDefaultPoller(this))
{

}

EventLoop::~EventLoop() {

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
