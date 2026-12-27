#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include "InetAddress.h"
#include "Callbacks.h"

#include <memory>
#include <atomic>
#include <string>

class EventLoop;
class Socket;
class Channel;
class TcpConnection : noncopyable, public std::enable_shared_from_this<TcpConnection> {
public:

    TcpConnection(
        EventLoop* loop,
        const std::string& name,
        int sockfd,
        const InetAddress& localAddr,
        const InetAddress& peerAddr
    );
    virtual ~TcpConnection();

    EventLoop* getLoop() const { return loop_; }
    const std::string& name() const { return name_; }
    const InetAddress& localAddress() const { return localAddr_; }
    const InetAddress& peerAddress() const { return peerAddr_; }

    bool connected() const { return state_ == kConnected; }
    virtual void send(const std::string& buf);
    virtual void shutdown();

    void setConnectionCallback(const mymuduo::Callbacks::ConnectionCallback& cb) { connectionCallback_ = cb; }
    void setMessageCallback(const mymuduo::Callbacks::MessageCallback& cb) { messageCallback_ = cb; }
    void setCloseCallback(const mymuduo::Callbacks::CloseCallback& cb) { closeCallback_ = cb; }
    virtual void setWriteCompleteCallback(const mymuduo::Callbacks::WriteCompleteCallback cb) {}

    void connectEstablished();
    void connectDestroyed();

protected:
    enum StateE { kDisconnected, kConnecting, kConnected, kDisconnecting };

    virtual void handleRead(Timestamp receiveTime);
    virtual void handleWrite();
    void handleClose();
    void handleError();

    virtual void sendInLoop(const void* message, size_t len);
    virtual void shutdownInLoop();

    void setState(StateE state) { state_ = state; }
    EventLoop* loop_;
    const std::string name_;
    std::atomic_int state_;
    bool reading_;

    std::unique_ptr<Socket> socket_;
    std::unique_ptr<Channel> channel_;

    InetAddress localAddr_, peerAddr_;

    mymuduo::Callbacks::ConnectionCallback connectionCallback_;
    mymuduo::Callbacks::MessageCallback  messageCallback_;
    mymuduo::Callbacks::CloseCallback closeCallback_;

    std::string inputBuffer_, outputBuffer_;

};
