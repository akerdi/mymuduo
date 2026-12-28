# Read And Write Logic

之前为了读写简单, 以字符串简单代替.

字符串无法替代Buffer 实现的内置状态机管理读写状态及区域, 为了实现这类同样需要增加其他手段, 所以增加Buffer 类来管理用户输入/输出.

## Buffer

用户输入/输出数据 都有对应的Buffer 对象管理自己的内存.

socket 接收数据 -> Buffer 写入writable 缓冲区

socket 写出数据 -> Buffer 写出readable 缓冲区

```cpp
class Buffer {
public:
    static const size_t kCheapPrepend = 8, kInitialSize = 1024;

    explicit Buffer(size_t initialSize = kInitialSize)
        : buffer_(kCheapPrepend + initialSize)
        , renderIndex_(kCheapPrepend)
        , writerIndex_(kCheapPrepend)
    {}

    size_t readableBytes() const {
        return writerIndex_ - readerIndex_;
    }
    size_t writableBytes() const {
        return buffer_.size() - writerIndex_;
    }
    size_t prependableBytes() const {
        return readerIndex_;
    }
    const char* peek() const {
        return begin() + readerIndex_;
    }
    void retrieve(size_t len) {
        if (len < readableBytes()) {
            readerIndex_ += len;
        } else {
            retrieveAll();
        }
    }
    void retrieveAll() { writerIndex_ = readerIndex_ = kCheapPrepend; }
    std::string retrieveAllAsString() {
        return retrieveAsString(readableBytes());
    }
    std::string retrieveAsString(size_t len) {
        std::string result(peek(), len);
        retrieve(len);
        return result;
    }

    ssize_t readFd(int fd, int* saveErrno);
    ssize_t writeFd(int fd, int* saveErrno);
    void append(const char* data, size_t len);

private:

    void ensureWritableBytes(size_t len) {
        if (writableBytes() < len) makeSpace(len);
    }
    /*  |0          |->readerIndex_           |->writerIndex_     size_
        |prepend    |         readable        |writable         |
        prependableBytes() = readerIndex_ (prepend + 已经读掉的)
        readableBytes() = writerIndex_ - readerIndex_ (有效未读数据, 不能操作)
        writableBytes() = size_ - writerIndex_ (末尾线程的空位)
    */
    void makeSpace(size_t len);

    char* beginWrite() { return begin() + writerIndex_; }
    const char* beginWrite() const { return begin() + writerIndex_; }
    char* begin() { return buffer_.data(); };
    const char* begin() const { return buffer_.data(); }
    std::vector<char> buffer_;
    size_t readerIndex_, writerIndex_;
}
```

Buffer 实际上就是管理一段连续的内存, 分为"前置缓冲区"(固定8bytes) | "可读缓冲区" | "可写缓冲区", 其中使用指针管理当前读取/写入状态.

- `const char* (Buffer::begin)()`: Buffer 开始指针(0')
- `const char* (Buffer::beginWrite)()`: Buffer 写指针(writerIndex_')
- `const char* (Buffer::peek)()`: Buffer 读指针(readerIndex_')
- `size_t (Buffer::readableBytes)()`: 可读区域大小(writerIndex_'-readerIndex_')
- `size_t (Buffer::writableBytes)()`: 可写区域大小(size() - writerIndex_')
+ 下面方法为重要
    - `void (Buffer::retrieve)(size_t)`: 可读区域减小(读指针右移)
    - `void (Buffer::retrieveAll)()`: 可读可写指针初始化('8bytes'|[reader|writer]index_)
    - `std::string (Buffer::retrieveAllAsString)()`: 获取可读区域内容, 并且指针初始化
    - `std::string (Buffer::retrieveAsString)(size_t)`: 获取固定大小可读区域内容, 并且可读指针右移
+ 重中之重
    - `size_t (Buffer::readFd)(int,int*)`: 读数据到可写分区
    - `size_t (Buffer::writeFd)(int,int*)`: 从可读分区写数据
    - `void (Buffer::append)(const char*,size_t)`: 拼接可写内容, 可写指针右移
    - `void (Buffer::makeSpace)(size_t)`: 整理空间(不足时补充更多空间)

消费内容方法 `retrieve`:

1. 先判别要消费掉的长度是否小于可读分区大小 -> 可读指针右移
2. 直接清空所有

消费并获得内容方法 `retrieveAsString`:

1. 先将数据获取到变量中
2. 消费内容
3. 返回变量数据

补充写的字符串 `append`:

1. 先判别空间是否足够(不够则`makeSpace`)
2. 将数据拷贝至可写空间
3. 可写指针右移

```cpp
void Buffer::retrieveAll(size_t len) {
    if (len < readableBytes()) {
        readerIndex_ += len;
    } else {
        retrieveAll();
    }
}
std::string retrieveAsString(size_t len) {
    std::string result(peek(), len);
    retrieve(len);
    return result;
}
void Buffer::ensureWritableBytes(size_t len) {
    if (writableBytes() < len) makeSpace(len);
}
void Buffer::append(const char* data, size_t len) {
    ensureWritableBytes(len);
    std::copy(data, data+len, beginWrite());
    writerIndex_ += len;
}
```

扩展可写区域 `makeSpace`:

1. 判别可写区域和已经消费后已读区域 >= 将要用到的大小 -> 说明挪一挪内存就行, 不用因此扩大内存
2. 将要写的内容比哪怕挪一挪后的空间还大, 就不如申请更大的空间了

```cpp
void Buffer::makeSpace(size_t len) {
    if (writableBytes() + prependableBytes() >= len+kCheapPrepend) {
        // 说明内存挪一挪就够用, 那就挪一挪
        size_t readable = readableBytes();
        /**
         * |-prepend-|-已读区域-readableBytes-|-writerIndex_ -|end
         * ->
         * |-prepend-|-readableBytes-|-writerIndex_ ---------|end
         * 可以看到, 可写区域变大了
         */
        std::copy(
            begin()+readerIndex_, begin()+writerIndex_,
            begin()+kCheapPrepend
        );
        readerIndex_ = kCheapPrepend;
        writerIndex_ = readerIndex_ + readable;
    } else {
        buffer_.resize(writerIndex_ + len);
    }
}
```

### Buffer::readFd

readFd:

还没开始读时:

|->prepend  |->[readerIndex_|writerIndex]                   |->end
|- 8bytes  -|-----------------------------------------------|

开始写入数据`::read`:

|->prepend  |->readerIndex_|        |->writerIndex_         |->end
|- 8bytes  -|xxxxxxxxxxxxxxxxxxxxxxx------------------------|

可以看到写入数据, 区间就是 `(writerIndex_ - readerIndex_)` 中间那一段, readerIndex_ 在这个条件下是不动的, 读进来多少, 将writerIndex 往后移动多少.

同时为了读更快, 使用iovec 技术, 同时读取两段, 加快读取速度:

```cpp
size_t Buffer::readFd(int fd, int* saveErrno) {
    char extrabuf[65536] = {0};
    struct iovec vec[2];
    const size_t writable = writableBytes();
    vec[0].iov_base = begin() + writerIndex_;
    vec[0].iov_len = writable;
    vec[1].iov_base = extrabuf;
    vec[1].iov_len = sizeof(extrabuf);
    // 如果可写分区 < 64kb 则选择2个vec, 保证至少每次读写能满足64kb 的快速写入
    const int iovcnt = (writable < sizeof(extrabuf)) ? 2 : 1;
    const size_t n = ::readv(fd, vec, iovcnt);
    if (n < 0) {
        *saveErrno = errno;
    } else if (n <= writable) {
        // 说明这次读进来, buffer 内存就够, 没有用到局部变量空间
        writerIndex_ += n;
    } else {
        // 先将可写指针移到末尾
        writerIndex_ = buffer_.size();
        // 填充更多数据到buffer 内存中(不够空间, 就会makeSpace)
        append(extrabuf, n-writable);
    }
    return n;
}
```

### Buffer::writeFd

writeFd:

首次会尝试直接写入目标大小 -> `sendInLoop`.

比如写入100bytes, 但是写入的缓冲区可能只进去40bytes, 那么剩余60bytes 则放进 outputBuffer_ 中(append), 给epoll 增加 EPOLL_OUT 事件后, LT 会不断触发写事件 -> handleWrite

还没开始读时:

|->prepend  |->[readerIndex_|writerIndex]                   |->end
|- 8bytes  -|-----------------------------------------------|

执行append后:

|->prepend  |->readerIndex_        |->writerIndex_         |->end
|- 8bytes  -|xxxxxxxxxxxxxxxxxxxxxxx------------------------|

开启EPOLL_OUT后, 接下来LT 进入handleWrite, 直到写完全:

|->prepend  |       |->readerIndex_|->writerIndex_          |->end
|- 8bytes  -|yyyyyyyxxxxxxxxxxxxxxxx------------------------|

上面可以看到, 这里是消费了多个y, `readerIndex_` 右移.

```cpp
ssize_t Buffer::writeFd(int fd, int* saveErrno) {
    ssize_t n = ::write(fd, peek(), readableBytes());
    if (n < 0) {
        *saveErrno = errno;
    } else {
        retrieve(n);
    }
    return n;
}
```

## TcpConnectionv2

TcpConnectionv2 补完TcpConnection 内容:

```cpp
// @-TcpConnectionv2.cpp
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
```

## TcpServerv4

最后完成TcpServerv4, TcpServerv4::newConnection 对接TcpConnectionv2 的内容.

TcpServerv4 中对所有TcpConnectionPtr 对象操作, 都放在 EventLoop::queueInLoop 中调用, 包括~TcpServerv4 的析构函数中对TcpConnection 的断开操作也是放在对应线程中操作, 保证所有连接的断开线程安全.

## 测试

        ./build/examples/ConnectionReadAndCloseWithRW_test

valgrind 日志:

```log
$valgrind --leak-check=full --show-leak-kinds=all  ./build/examples/ConnectionReadAndCloseWithRW_test

==67850== Memcheck, a memory error detector
==67850== Copyright (C) 2002-2024, and GNU GPL'd, by Julian Seward et al.
==67850== Using Valgrind-3.26.0 and LibVEX; rerun with -h for copyright info
==67850== Command: ./build/examples/ConnectionReadAndCloseWithRW_test
==67850== 
[INFO]2026/12/28 18:54:40 : func=updateChannel => fd=4 events=3 index=-1
[DEBUG]2026/12/28 18:54:40 : EventLoopv2 created 0x1ffefff3a0 in thread 67850
[INFO]2026/12/28 18:54:40 : func=updateChannel => fd=7 events=3 index=-1
[DEBUG]2026/12/28 18:54:40 : EventLoopv2 created 0x5ac2bc0 in thread 67944
[INFO]2026/12/28 18:54:40 : EventLoop 0x5ac2bc0 start looping.
[INFO]2026/12/28 18:54:40 : func=poll => fd total count: 1
[INFO]2026/12/28 18:54:40 : func=updateChannel => fd=9 events=3 index=-1
[DEBUG]2026/12/28 18:54:40 : EventLoopv2 created 0x62c3bc0 in thread 67945
[INFO]2026/12/28 18:54:40 : EventLoop 0x62c3bc0 start looping.
[INFO]2026/12/28 18:54:40 : func=poll => fd total count: 1
[INFO]2026/12/28 18:54:40 : func=updateChannel => fd=11 events=3 index=-1
[DEBUG]2026/12/28 18:54:40 : EventLoopv2 created 0x6ac4bc0 in thread 67946
[INFO]2026/12/28 18:54:40 : EventLoop 0x6ac4bc0 start looping.
[INFO]2026/12/28 18:54:40 : func=poll => fd total count: 1
[INFO]2026/12/28 18:54:40 : func=updateChannel => fd=5 events=3 index=-1
[INFO]2026/12/28 18:54:40 : server start on port: 18000
[INFO]2026/12/28 18:54:40 : EventLoop 0x1ffefff3a0 start looping.
[INFO]2026/12/28 18:54:40 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:46 : 1 events happended
[INFO]2026/12/28 18:54:46 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:46 : TcpServer::newConnection [tcpServer] - new connection [tcpServer-127.0.0.1:18000#0] from 127.0.0.1:43176
[INFO]2026/12/28 18:54:46 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:46 : 1 events happended
[INFO]2026/12/28 18:54:46 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:47 : func=updateChannel => fd=12 events=3 index=-1
[INFO]2026/12/28 18:54:47 : onConnection new connection
[INFO]2026/12/28 18:54:47 : Connection UP: 127.0.0.1:43176
[INFO]2026/12/28 18:54:47 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:49 : 1 events happended
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:49 : result: akerdi

[INFO]2026/12/28 18:54:49 : func=updateChannel => fd=12 events=7 index=1
[INFO]2026/12/28 18:54:49 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:49 : 1 events happended
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 4
[INFO]2026/12/28 18:54:49 : func=updateChannel => fd=12 events=3 index=1
[INFO]2026/12/28 18:54:49 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:49 : 2 events happended
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 17
[INFO]2026/12/28 18:54:49 : handleClose fd=12 state=3
[INFO]2026/12/28 18:54:49 : func=updateChannel => fd=12 events=0 index=1
[INFO]2026/12/28 18:54:49 : onConnection connect shutdown!
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:49 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:49 : 1 events happended
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:49 : TcpServerv3::removeConnectionInLoop [tcpServer] - connection tcpServer-127.0.0.1:18000#0 

[INFO]2026/12/28 18:54:49 : func=poll => fd total count: 2
[INFO]2026/12/28 18:54:49 : 1 events happended
[INFO]2026/12/28 18:54:49 : channel handleEvent revent: 1
[INFO]2026/12/28 18:54:49 : func=removeChannel => fd=12

[INFO]2026/12/28 18:54:49 : TcpConnection::dtor[tcpServer-127.0.0.1:18000#0] at fd=12 state=0 

[INFO]2026/12/28 18:54:49 : Channel(12) dtor...
[INFO]2026/12/28 18:54:49 : Socket(12) dtor...
[INFO]2026/12/28 18:54:49 : func=poll => fd total count: 1
^Csig_handler - signal::: 2
[INFO]2026/12/28 18:54:52 : EventLoop 0x1ffefff3a0 stop looping.
[DEBUG]2026/12/28 18:54:52 : loop quiting...
[DEBUG]2026/12/28 18:55:10 : poll epoll_wait timeout!
[INFO]2026/12/28 18:55:10 : func=poll => fd total count: 1
[DEBUG]2026/12/28 18:55:10 : poll epoll_wait timeout!
[INFO]2026/12/28 18:55:10 : func=poll => fd total count: 1
[DEBUG]2026/12/28 18:55:19 : poll epoll_wait timeout!
[INFO]2026/12/28 18:55:19 : EventLoop 0x5ac2bc0 stop looping.
[INFO]2026/12/28 18:55:19 : func=updateChannel => fd=7 events=0 index=1
[INFO]2026/12/28 18:55:19 : func=removeChannel => fd=7

[INFO]2026/12/28 18:55:19 : Channel(7) dtor...
[DEBUG]2026/12/28 18:55:40 : poll epoll_wait timeout!
[INFO]2026/12/28 18:55:40 : func=poll => fd total count: 1
[DEBUG]2026/12/28 18:55:40 : poll epoll_wait timeout!
[INFO]2026/12/28 18:55:40 : EventLoop 0x62c3bc0 stop looping.
[INFO]2026/12/28 18:55:40 : func=updateChannel => fd=9 events=0 index=1
[INFO]2026/12/28 18:55:40 : func=removeChannel => fd=9

[INFO]2026/12/28 18:55:40 : Channel(9) dtor...
[DEBUG]2026/12/28 18:56:10 : poll epoll_wait timeout!
[INFO]2026/12/28 18:56:10 : EventLoop 0x6ac4bc0 stop looping.
[INFO]2026/12/28 18:56:10 : func=updateChannel => fd=11 events=0 index=1
[INFO]2026/12/28 18:56:10 : func=removeChannel => fd=11

[INFO]2026/12/28 18:56:10 : Channel(11) dtor...
[INFO]2026/12/28 18:56:10 : Channel(5) dtor...
[INFO]2026/12/28 18:56:10 : Socket(5) dtor...
[INFO]2026/12/28 18:56:10 : func=updateChannel => fd=4 events=0 index=1
[INFO]2026/12/28 18:56:10 : func=removeChannel => fd=4

[INFO]2026/12/28 18:56:10 : Channel(4) dtor...
==67850== 
==67850== HEAP SUMMARY:
==67850==     in use at exit: 0 bytes in 0 blocks
==67850==   total heap usage: 326 allocs, 326 frees, 93,446 bytes allocated
==67850== 
==67850== All heap blocks were freed -- no leaks are possible
==67850== 
==67850== For lists of detected and suppressed errors, rerun with: -s
==67850== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)
```


