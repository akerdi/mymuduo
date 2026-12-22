#include "Channel.h"
#include "EventLoop.h"
#include "Logger.h"

#include    <sys/epoll.h>

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI;
const int Channel::kWriteEvent = EPOLLOUT;

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop)
    , fd_(fd)
    , events_(kNoneEvent)
    , revents_(kNoneEvent)
    , index_(kNew)
    , tied_(false)
{

}

Channel::~Channel() {
    LOG_INFO("Channel(%d) dtor...", fd_);
}

void Channel::handleEvent(Timestamp receiveTime) {
    // 如果绑定过**拥有者**
    // 把**拥有者**的引用计数+1
    // 至少保持到当前作用域结束一直能使用**拥有者**
    if (tied_) {
        std::shared_ptr<void> guard = tie_.lock();
        if (guard) {
            handleEventWithGuard(receiveTime);
        }
    } else {
        handleEventWithGuard(receiveTime);
    }
}

void Channel::remove() {
    // Channel 通过EventLoop 执行删除自身
    loop_->removeChannel(this);
}
void Channel::tie(const std::shared_ptr<void>& obj) {
    tie_ = obj;
    tied_ = true;
}

void Channel::update() {
    // Channel 通过EventLoop -> Poller 执行申请更新 fd_ 的事件状态
    loop_->updateChannel(this);
}
void Channel::handleEventWithGuard(Timestamp receiveTime) {
    LOG_INFO("channel handleEvent revent: %d", revents_);
    if ((revents_ & EPOLLHUP) && !(revents_ & EPOLLIN)) {
        if (closeCallback_) {
            closeCallback_();
        }
    }
    if (revents_ & EPOLLERR) {
        if (errorCallback_) {
            errorCallback_();
        }
    }
    if (revents_ & EPOLLIN) {
        if (readCallback_) {
            readCallback_(receiveTime);
        }
    }
    if (revents_ & EPOLLOUT) {
        if (writeCallback_) {
            writeCallback_();
        }
    }
}
