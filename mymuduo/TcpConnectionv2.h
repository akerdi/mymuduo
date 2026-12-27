#pragma once

#include "TcpConnection.h"
#include "Buffer.h"

class TcpConnectionv2 : public TcpConnection {
public:
    TcpConnectionv2(
        EventLoop* loop,
        const std::string& name,
        int sockfd,
        const InetAddress& localAddr,
        const InetAddress& peerAddr
    );

    void send(const std::string& buf) override;
    void shutdown() override;

    void setWriteCompleteCallback(mymuduo::Callbacks::WriteCompleteCallback cb) override { writeCompleteCallback_ = cb; }
    void setHighWaterMarkCallback(mymuduo::Callbacks::HighWaterMarkCallback cb) { highWaterCallback_ = cb; }
private:

    void handleRead(Timestamp receiveTime) override;
    void handleWrite() override;

    void sendInLoop(const void* message, size_t len) override;
    void shutdownInLoop() override;

    Buffer inputv2Buffer_, outputv2Buffer_;

    mymuduo::Callbacks::WriteCompleteCallback writeCompleteCallback_;
    mymuduo::Callbacks::HighWaterMarkCallback highWaterCallback_;
    size_t highWaterMark_;

};
