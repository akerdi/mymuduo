#pragma once

#include "noncopyable.h"
#include "Callbacks.h"

#include <functional>
#include <memory>

using namespace mymuduo::Callbacks;

class EventLoop;
class Channel : noncopyable {
public:
    // Channel生命状态
    enum Index { kNew = -1, kAdded = 1, kDeleted = 2 };

    Channel(EventLoop* loop, int fd);
    ~Channel();

    void handleEvent(Timestamp receiveTime);

    void setReadCallback(ReadEventCallback cb) { readCallback_ = cb; }
    void setWriteCallback(EventCallback cb) { writeCallback_ = cb; }
    void setCloseCallback(EventCallback cb) { closeCallback_ = cb; }
    void setErrorCallback(EventCallback cb) { errorCallback_ = cb; }

    // 防止当channel 被手动remove掉, channel 还在执行回调操作
    void tie(const std::shared_ptr<void>&);
    void set_revents(int revt) { revents_ = revt; }

    // 设置fd 相应事件状态
    void enableReading() { events_ |= kReadEvent; update(); }
    void disableReading() { events_ &= ~kReadEvent; update(); }
    void enableWriting() { events_ |= kWriteEvent; update(); }
    void disableWriting() { events_ &= ~kWriteEvent; update(); }
    void set_index(Index idx) { index_ = idx; }
    void remove();


    int fd() const { return fd_; }
    int events() const { return events_; }
    bool isNoneEvent() const { return events_ == kNoneEvent; }
    void disableAll() { events_ = kNoneEvent; update(); }
    bool isWriting() const { return events_ & kWriteEvent; }
    bool isReading() const { return events_ & kReadEvent; }
    Index index() { return index_; }
    EventLoop* ownerLoop() { return loop_; }

private:
    void update();
    void handleEventWithGuard(Timestamp receiveTime);

private:

    static const int kNoneEvent, kReadEvent, kWriteEvent;

    EventLoop* loop_;
    const int fd_;
    // 关心的事件
    int events_;
    // 实际发生的事件记录
    int revents_;
    // Channel 生命状态记录
    Index index_;

    // 用来观察自己是否还存在
    std::weak_ptr<void> tie_;
    bool tied_;

    ReadEventCallback readCallback_;
    EventCallback writeCallback_;
    EventCallback closeCallback_;
    EventCallback errorCallback_;

};
