#include "TcpConnectionv2.h"
#include "Socket.h"
#include "Logger.h"
#include "Channel.h"
#include "EventLoop.h"

#include <unistd.h>

TcpConnectionv2::TcpConnectionv2(
    EventLoop* loop,
    const std::string& name,
    int sockfd,
    const InetAddress& localAddr,
    const InetAddress& peerAddr
)
    : TcpConnection(loop, name, sockfd, localAddr, peerAddr)
    , highWaterMark_(64*1024*1024) // 64M
{
    channel_->setWriteCallback([this]() {
        this->handleWrite();
    });
}

void TcpConnectionv2::handleRead(Timestamp receiveTime) {
    int saveErrno = 0;
    ssize_t n = inputv2Buffer_.readFd(socket_->fd(), &saveErrno);
    if (n > 0) {
        messageCallback_(shared_from_this(), &inputv2Buffer_, receiveTime);
    } else if (n == 0) {
        handleClose();
    } else {
        errno = saveErrno;
        LOG_ERROR("TcpConnectionv2::handleRead");
        handleError();
    }
}
void TcpConnectionv2::handleWrite() {
    if (channel_->isWriting()) {
        int savedErrno = 0;
        ssize_t n = outputv2Buffer_.writeFd(socket_->fd(), &savedErrno);
        if (n > 0) {
            if (outputv2Buffer_.readableBytes() == 0) {
                // 消费完所有数据, 则停止EPOLL_OUT 事件
                channel_->disableWriting();
                loop_->queueInLoop([this]() {
                    if (writeCompleteCallback_) writeCompleteCallback_(shared_from_this());
                });
            }
            if (state_ == kDisconnecting) {
                shutdownInLoop();
            }
        } else {
            LOG_ERROR("TcpConnection::handleWrite");
        }
    } else {
        LOG_ERROR("TcpConnection fd=%d is down, no more writing", channel_->fd());
    }
}

void TcpConnectionv2::sendInLoop(const void* message, size_t len) {
    ssize_t nwrote = 0;
    size_t remaining = len;
    bool faultError = false;
    if (state_ == kDisconnected) {
        LOG_ERROR("disconnected, give up writing");
        return;
    }
    /**
     * 说明当前不是写信号, 同时写缓冲区为空
     * -> 直接发送
     * + 发成功
     *  -如果发送完全, 则完结; 没有发送完全, 转给LT 写信号
     * + 发失败
     *  - EAGAIN 错误: 将剩余未写完全放到 outputBuffer 中
     *  - EPIPE || ECONNRRESET 错误: 啥也不做
     */
    // 
    // + 发成功
    
    // 如果发送完全, 则完结; 没有发送完全, 转给LT 写信号
    if (!channel_->isWriting() && outputv2Buffer_.readableBytes() == 0) {
        nwrote = ::write(socket_->fd(), message, len);
        if (nwrote >= 0) {
            remaining = len - nwrote;
            if (remaining == 0) {
                if (writeCompleteCallback_) {
                    loop_->queueInLoop(
                        std::bind(writeCompleteCallback_, shared_from_this())
                    );
                }
            }
        } else {
            if (errno != EWOULDBLOCK) {
                LOG_ERROR("TcpConnectionv2::sendInLoop");
                if (errno == EPIPE || errno == ECONNRESET) {
                    faultError = true;
                }
            }
        }
    }
    if (!faultError && remaining > 0) {
        size_t oldLen = outputv2Buffer_.readableBytes();
        // 判别新加进的数据, 首次超过了高水位线
        if (oldLen + remaining >= highWaterMark_
            && oldLen < highWaterMark_
        ) {
            if (highWaterCallback_) {
                loop_->queueInLoop(
                    std::bind(highWaterCallback_, shared_from_this(), oldLen + remaining)
                );
            }
        }
        outputv2Buffer_.append((char*)message + nwrote, remaining);
        if (!channel_->isWriting()) {
            channel_->enableWriting();
        }
    }

}

void TcpConnectionv2::shutdown() {
    if (state_ == kConnected) {
        setState(kDisconnecting);
        loop_->runInLoop(
            std::bind(&TcpConnectionv2::shutdownInLoop, this)
        );
    }
}
void TcpConnectionv2::shutdownInLoop() {
    if (!channel_->isWriting()) {
        socket_->shutdownWrite();
    }
}

void TcpConnectionv2::send(const std::string& buf) {
    if (state_ == kConnected) {
        if (loop_->isInLoopThread()) {
            sendInLoop(buf.c_str(), buf.size());
        } else {
            loop_->runInLoop(
                std::bind(&TcpConnectionv2::sendInLoop, this, buf.c_str(), buf.size())
            );
        }
    }
}
