#pragma once

#include "TcpServerv3.h"

class EventLoopThreadPool;
class TcpServerv4 : public TcpServerv3 {
public:
    TcpServerv4(
        EventLoop* loop,
        const InetAddress& listenAddr,
        const std::string& nameArg,
        TcpServerOption option=kNoReusePort
    );
    virtual ~TcpServerv4();

    void setThreadNum(int numThreads);
    void start() override;

    void setThreadInitCallback(const ThreadInitCallback& cb) { threadInitCallback_ = cb; }
    void setWriteCompleteCallback(const mymuduo::Callbacks::WriteCompleteCallback& cb) { writeCompleteCallback_ = cb; }

    void newConnection(int sockfd, const InetAddress& peerAddr) override;
    void removeConnection(const TcpConnectionPtr& conn) override;
    void removeConnectionInLoop(const TcpConnectionPtr& conn) override;

protected:

    // 计算Connection 个数
    int nextConnId_;

    ThreadInitCallback threadInitCallback_;
    // one loop per thread
    std::shared_ptr<EventLoopThreadPool> threadPool_;

    mymuduo::Callbacks::WriteCompleteCallback writeCompleteCallback_;

private:
    std::string getNextConnctionName();

};

