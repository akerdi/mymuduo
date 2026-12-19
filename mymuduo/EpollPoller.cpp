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
    LOG_INFO("func=%s => fd total count: %lu", __FUNCTION__, channels_.size());
    int numEvents = epoll_wait(epollfd_, events_.data(), static_cast<int>(events_.size()), timeout);
    int saveErrno = errno;
    Timestamp now(Timestamp::now());
    if (numEvents > 0) {
        LOG_INFO("%d events happended", numEvents);
        fillActiveChannels(numEvents, activeChannels);
        // 判断是否扩容events_ 大小
        if (numEvents == events_.size()) {
            events_.resize(events_.size() * 2);
        }
    } else if (numEvents == 0) {
        LOG_DEBUG("%s epoll_wait timeout!", __FUNCTION__);
    } else {
        if (saveErrno != EINTR) {
            errno = saveErrno;
            LOG_ERROR("EpollPoller::poll() error(%d)!", errno);
        }
    }
    return now;
}

void EpollPoller::fillActiveChannels(int numEvents, ChannelList* activeChannels) const {
    for (int i = 0; i < numEvents; i++) {
        Channel* channel = static_cast<Channel*>(events_[i].data.ptr);
        channel->set_revents(events_[i].events);
        activeChannels->push_back(channel);
    }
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

