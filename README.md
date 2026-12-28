# mymuduo

mymuduo 是学习 muduo 库的学习项目.

基于 muduo 库最小化功能, 不断迭代, 剪除不必要的功能, 渐进式的学习为目标.

## lesson

+ [lesson 000](./lesson/000_Basic1.md)
    - 基础类实现
    - InetAddress 管理 ip / port
    - Socket 管理socketfd
    - Acceptor 管理接收类
    - TcpServer 对外暴露的类
+ [lesson 001](./lesson/001_Basic2.md)
    - Timestamp 时间管理类
    - Logger 日志打印类
    + Channel 本章核心
        - 事件通道类, 管理事件需求/事件过程
    - Acceptor 管理自身的Channel 对象
    - 实现了服务端socket 创建
+ [lesson 002](./lesson/002_Listen.md)
    - TcpServerv2 实现服务端socket 的listen
    - 提前了解Poller / EpollPoller 管理epoll 相关功能的类
+ [lesson 003](./lesson/003_LoopAndAccept.md)
    - EventLoop 管理业务的loop
    - 分发poller业务 给EpollPoller::poll
    - 获得活跃Channel 转发channel 处理
    - 实现了客户端同服务端完整的连接
+ [lesson 004](./lesson/004_ConnectionReadAndCloseWithRW.md)
    - TcpServerv3 完成对客户端连接的管理
    - TcpConnection 管理客户端连接的Socket / Channel 对象的管理
    - 实现客户端连接 / 断开 等功能
+ [lesson 005](./lesson/005_EventLoop_wakeup.md)
    - EventLoop 增加唤醒阻塞功能
    - EventLoop 在一次loop 之后增加额外任务
+ [lesson 006](./lesson/006_EventLoopThreadPool.md)
    - Thread 实现
    - EventLoopThread 实现
    - EventLoopThreadPool 实现
+ [lesson 007](./lesson/007_OneloopPerThread.md)
    - One loop per thread
    - 实现了完整的多线程处理连接功能
+ [lesson 008](./lesson/008_RWLogic.md)
    - 实现Buffer 类
    - 实现TcpConnection read / write
    - 实现TcpServer 业务

## ref

该学习计划是基于bilibili 视频 [手写C++ Muduo 网络库项目](https://www.bilibili.com/video/BV1UE4m1R72y/?spm_id_from=333.1391.0.0&p=54&vd_source=fb5811736a06f69fda9a3f73dc8d3d8f) 的原码, 原视频按一个模块一个模块学习. 当前仓库将该学习计划转为按功能步进式学习目标, 达到深入学习, 达到牢牢记住的方法.
