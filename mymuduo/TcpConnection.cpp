#include "TcpConnection.h"
#include "Logger.h"
#include "Channel.h"
#include "EventLoop.h"
#include "Socket.h"

#include <sys/socket.h>
#include <unistd.h>

TcpConnection::TcpConnection(
    EventLoop* loop,
    const std::string& name,
    int sockfd,
    const InetAddress& localAddr,
    const InetAddress& peerAddr
)
    : loop_(loop)
    , name_(name)
    , state_(kConnecting)
    , reading_(true)
    , socket_(new Socket(sockfd))
    , channel_(new Channel(loop, sockfd))
    , localAddr_(localAddr)
    , peerAddr_(peerAddr)
{
    channel_->setReadCallback([this](Timestamp t) {
        this->handleRead(t);
    });
    channel_->setCloseCallback([this]() {
        this->handleClose();
    });
    channel_->setErrorCallback([this]() {
        this->handleError();
    });
    socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection() {
    LOG_INFO("TcpConnection::dtor[%s] at fd=%d state=%d \n",
        name_.c_str(), channel_->fd(), (int)state_);
}

void TcpConnection::connectEstablished() {
    setState(kConnected);
    channel_->tie(shared_from_this());
    channel_->enableReading();

    if (connectionCallback_) {
        connectionCallback_(shared_from_this());
    }
}

void TcpConnection::connectDestroyed() {
    if (state_ == kConnected) {
        setState(kDisconnected);
        channel_->disableAll();
        if (connectionCallback_) {
            connectionCallback_(shared_from_this());
        }
    }
    channel_->remove();
}


void TcpConnection::handleRead(Timestamp receiveTime) {
    char buf[1024] = {0};
    ssize_t buf_len = sizeof(buf);
    ssize_t n = ::read(channel_->fd(), buf, buf_len);
    if (n > 0) {
        inputBuffer_ = buf;
        LOG_INFO("%s - receive message: %s \n", __FUNCTION__, inputBuffer_.c_str());
        // messageCallback_(shared_from_this(), inputBuffer_, receiveTime);
    } else if (n == 0) {
        handleClose();
    } else {
        LOG_ERROR("TcpConnection::handleRead");
    }
}

void TcpConnection::handleClose() {
    LOG_INFO("%s fd=%d state=%d", __FUNCTION__, channel_->fd(), (int)state_);
    setState(kDisconnected);
    channel_->disableAll();

    TcpConnectionPtr connPtr(shared_from_this());
    if (connectionCallback_) connectionCallback_(connPtr);
    if (closeCallback_) closeCallback_(connPtr);
}

void TcpConnection::handleError() {
    int optval;
    socklen_t optlen = sizeof(optval);
    int err = 0;
    if (0 !=getsockopt(channel_->fd(), SOL_SOCKET, SO_ERROR, &optval, &optlen)) {
        err = errno;
    } else {
        err = optval;
    }

    LOG_ERROR("%s name: %s - SO_ERROR:%d", __FUNCTION__, name_.c_str(), err);
}

void TcpConnection::handleWrite() {}
void TcpConnection::sendInLoop(const void* message, size_t len) {}
void TcpConnection::shutdownInLoop() {}

void TcpConnection::send(const std::string& buf) {
    ssize_t nwrote = write(channel_->fd(), buf.c_str(), buf.length());
    if (nwrote > 0) {
        LOG_INFO("TcpConnection::send success");
    } else {
        LOG_ERROR("TcpConnection::send fail: %d", errno);
    }
}
void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        setState(kDisconnecting);
        if (!channel_->isWriting()) {
            socket_->shutdownWrite();
        }
    }
}
