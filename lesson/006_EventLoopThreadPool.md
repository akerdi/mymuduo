# EventLoopThreadPool

线程池, 在下一章 one loop per thread 之前, 先实现线程池相关的类: Thread / EventLoopThread / EventLoopThreadPool


## EventLoopThreadPool

上面是调用的实现, TcpServerv4 持有的EventLoopThreadPool 启动start 一次性启动多个线程, 每个线程中包含EventLoop 唯一业务处理对象:

```cpp
class EventLoopThreadPool : noncopyable {
public:
    EventLoopThreadPool(EventLoop* baseLoop, const std::string& nameArg);
    ~EventLoopThreadPoll();

    void setThreadNum(int numThreads) { numThreads_ = numThreads; }
    void start(const ThreadInitCallback& cb=ThreadInitCallback());

    EventLoop* getNextLoop();

private:
    // 外部提供的 mainloop
    EventLoop* baseLoop_;
    // 取个名字
    std::string name_;
    bool started_;
    int numThreads_;
    // 用于getNextLoop round robin 获取下一个线程对应的EventLoop 对象
    int next_;
    // 保存所有的线程对象
    std::vector<std::unique_ptr<EventLoopThread>> threads_;
    // 保存所有的EventLoop 对象
    std::vector<EventLoop*> loops_;
};
```
实现部分:

```cpp
EventLoop* EventLoopThreadPool::getNextLoop(
    // 默认用mainloop
    EventLoop* loop = baseLoop_;
    if (!loops_.empty()) {
        loop = loops_[next_];
        next_++;
        if (next_ >= loops_.size()) {
            next_ = 0;
        }
    }
    return loop;
)
void EventLoopThreadPool::start(const ThreadInitCallback& cb) {
    started_ = true;
    for (int i = 0;i < numThreads_; i++) {
        char buf[name_.size()+32];
        snprintf(buf, sizeof(buf), "%s%d", name_.c_str(), i);
        EventLoopThread* t = new EventLoopThread(cb, buf);
        threads_.push_back(std::unique_ptr<EventLoopThread>(t));
        loops_.push_back(t->startLoop());
    }
    if (numThreads_ == 0) {
        if (cb) cb(baseLoop_);
    }
}
```
可以看到 start 函数就是遍历创建EventLoopThread, 而 EventLoopThread 管理着 Thread 类, 当EventLoopThread 启动 Thread 线程实例后, 生成对应的EventLoopv2 对象:

## EventLoopThread

```cpp
// @-EventLoopThread.h

class EventLoopThread : noncopyable {
public:
    EventLoopThread(const ThreadInitCallback& cb=ThreadInitCallback(),const std::string& name=std::string());
    ~EventLoopThread();
    EventLoop* startLoop();
private:
    void threadFunc();

    // 当前生成的EventLoop 对象
    EventLoop* loop_;
    // 是否正在析构
    bool exiting_;
    // 开启的分线程
    Thread thread_;
    // 互斥变量, 保护 loop_ 参数的赋值
    std::mutex mutex_;
    // 条件变量, 确保开启线程后阻塞直到 loop_ 被成功赋值
    std::condition_variable cond_;
    ThreadInitCallback callback_;
};
```

实现:

```cpp
EventLoopThread::EventLoopThread(const ThreadInitCallback& cb,const std::string& name)
    : loop_(nullptr)
    , exiting_(false)
    , thread_([this]() { threadFunc(); })
    , mutex_()
    , cond_()
    , callback_(cb)
{
}
EventLoopThread::~EventLoopThread() {
    exiting_  = true;
    if (loop_ != nullptr) {
        loop_->quit();
        thread_.join();
    }
}
EventLoop* EventLoopThread::startLoop() {
    thread_.start();

    EVentLoop* loop = nullptr;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [&]() { return loop_ != nullptr; });
        loop = loop_;
    }
    return loop;
}
void EventLoopThread::threadFunc() {
    EventLoopv2 loop;
    if (callback_) callback_(&loop);
    {
        std::unique_lock<std::mutex> lock(mutex_);
        loop_ = &loop;
        cond_.notify_one();
    }
    loop.loop();

    std::unique_lock<std::mutex> lock(mutex_);
    loop_ = nullptr;
}
```

析构的时候, 记得将线程join 到当前线程, 保证线程分离/同步状态被处理过.

`threadFunc` 就是分线程执行的方法, 线程中生成了局部变量 EventLoopv2 对象, 告知mainloop 线程条件信息: loop_ 已经被赋值了; loop.loop 及执行的while 循环的阻塞, 直到被quit 则该行结束, 执行完 loop_ 对象清空后, 线程即将终止.

```
[主线程 / mainLoop]
EventLoopThreadPool(由TcpServerv4 持有)
    |
    |- baseLoop_    主线程 EventLoop(Acceptor 所在)
    |- threads_ : vector<unique_ptr<EventLoopThread>>   <- start() 循环填充
    |- loops_   : vector<EventLoop*>                    <- startLoop() 返回值填充(强行同步异步线程)
    |_ next_    : 轮询索引
        |- TcpServer::start
        |- threadPool_->start()
|'''''''''''''''''''''''''''''''''''''''''''''''''
| for (i = 0; i < numThreads_; i++)
|   1. new EventLoopThread(cb, buf) // 内部构造Thread 对象, 绑定 threadFunc
|   2. threads_.push_back(t)
|   3. loops_.push_back(t->startLoop())
|       |
|       |- thread_.start()  ---------   |
|       |- cond_.wait() 等待loop_ 就绪   |
|_______┼_______________________________|
        |                               |
        |                   ````````````````````
        |                   [信线程 / IO 线程 #i]
        |                   ````````````````````
        |                               |- threadFunc()             开始执行
        |                               |- EventLoopv2 loop         <- 在栈上创建
        |                               |- { std::unique_lock<std::mutex> lock(mutex_);
        |                               |- loop_ = &loop
        | <-----------------------------|- cond_.notify_one();      -> 唤醒主线程
        |- startLoop() 返回 loop_ 指针   |- }
        |- loops_push_back(loop)        |- loop.loop()              <- epoll_wait 阻塞在此
        |                               \/
        \/
```

## Thread

Thread 就是用于管理线程的对象类:

```cpp
class Thread : noncopyable {
public:
    explicit Thread(ThreadFunc func, const std::string& name=std::string());
    ~Thread();

    void start();
    void join();
private:
    void setDefaultName();

    bool started_;
    bool joined_;
    std::shared_ptr<std::thread> thread_;

    pid_t tid_;
    ThreadFunc func_;
    std::string name_;
    static std::atomic_int numCreated_;
};
```

实现:

```cpp
std::atomic_int Thread::numCreated_(0);

Thread::Thread(ThreadFunc func, const std::string& name)
    : started_(false)
    , joined_(false)
    , tid_(0)
    , func_(std::move(func))
    , name_(name)
{
    setDefaultName();
}
void Thread::setDefaultName() {
    int num = ++numCreated_;
    if (name_.empty()) {
        char buf[32] = {0};
        snprintf(buf, sizeof(buf), "Thread%d", num);
        name_ = buf;
    }
}
void Thread::start() {
    started_ = true;
    sem_t sem;
    sem_init(&sem, false, 0);
    thread_ = std::shared_ptr<std::thread>(new std::thread([&]() {
        tid_ = CurrentThread::tid();
        sem_post(&sem);
        func_();
    }));
    sem_wait(&sem);
    sem_destroy(&sem);
}
void Thread::join() {
    joined_ = true;
    thread_->join();
}
Thread::~Thread() {
    if (started_ && !joined_) {
        thread_->detach();
    }
}
```