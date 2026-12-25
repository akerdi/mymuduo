#pragma once


#include "TcpServerv2.h"
#include "Callbacks.h"

#include <unordered_map>

class TcpServerv3 : public TcpServerv2 {
public:
    TcpServerv3(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    );
    virtual ~TcpServerv3() {}

    void setConnectionCallback(const mymuduo::Callbacks::ConnectionCallback cb) { connectionCallback_ = cb; }
    void setMessageCallback(const mymuduo::Callbacks::MessageCallback cb) { messageCallback_ = cb; }

protected:

    virtual void newConnection(int sockfd, const InetAddress& peerAddr);
    virtual void removeConnection(const TcpConnectionPtr& conn);
    virtual void removeConnectionInLoop(const TcpConnectionPtr& conn);

    using ConnectionMap = std::unordered_map<std::string, TcpConnectionPtr>;

    mymuduo::Callbacks::ConnectionCallback connectionCallback_;
    mymuduo::Callbacks::MessageCallback messageCallback_;

    ConnectionMap connections_;

};


