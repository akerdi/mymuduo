#include "EpollPoller.h"
#include "Channel.h"
#include "Logger.h"
#include "Timestamp.h"
#include "Poller.h"

#include <unistd.h>

EpollPoller::EpollPoller(EventLoop* loop)
    : Poller(loop)
    , epollfd_(epoll_create1(EPOLL_CLOEXEC))
    , events_(kInitEventListSize)
{
    if (epollfd_ < 0) {
        LOG_FATAL("epoll_create error: %d\n", errno);
    }
}

EpollPoller::~EpollPoller() {
    close(epollfd_);
}

Timestamp EpollPoller::poll(int timeout, ChannelList* activeChannels) {
    Timestamp now(Timestamp::now());
    return now;
}

void EpollPoller::updateChannel(Channel* channel) {
    const auto index = channel->index();
    LOG_INFO("func=%s => fd=%d events=%d index=%d", __FUNCTION__, channel->fd(), channel->events(), index);

    if (index == Channel::kNew || index == Channel::kDeleted) {
        if (index == Channel::kNew) {
            int fd = channel->fd();
            channels_[fd] = channel;
        }
        channel->set_index(Channel::kAdded);
        update(EPOLL_CTL_ADD, channel);
    } else {
        int fd = channel->fd();
        if (channel->isNoneEvent()) {
            update(EPOLL_CTL_DEL, channel);
            channel->set_index(Channel::kDeleted);
        } else {
            update(EPOLL_CTL_MOD, channel);
        }
    }
}

void EpollPoller::removeChannel(Channel* channel) {
    int fd = channel->fd();
    channels_.erase(fd);

    LOG_INFO("func=%s => fd=%d\n", __FUNCTION__, fd);

    int index = channel->index();
    if (index == Channel::kAdded) {
        update(EPOLL_CTL_DEL, channel);
    }
    channel->set_index(Channel::kNew);
}

void EpollPoller::update(int operation, Channel* channel) {
    epoll_event event{};
    event.data.ptr = channel;
    event.events = channel->events();

    if (epoll_ctl(epollfd_, operation, channel->fd(), &event) < 0) {
        if (operation == EPOLL_CTL_DEL) {
            LOG_ERROR("epoll_ctl del error: %d\n", errno);
        } else {
            LOG_FATAL("epoll_ctl %d error: %d\n", operation, errno);
        }
    }
}

