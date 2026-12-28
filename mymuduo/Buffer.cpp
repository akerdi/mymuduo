#include "Buffer.h"

#include <errno.h>
#include <sys/uio.h>
#include <unistd.h>

// 从fd上读取数据, Poller工作在LT 模式
ssize_t Buffer::readFd(int fd, int* saveErrno) {
    char extrabuf[65536] = {0};
    struct iovec vec[2];
    // Buffer 底层缓冲区剩余的可写空间大小
    const ssize_t writable = writableBytes();
    vec[0].iov_base = begin() + writerIndex_;
    vec[0].iov_len = writable;

    vec[1].iov_base = extrabuf;
    vec[1].iov_len = sizeof(extrabuf);

    const int iovcnt = (writable < sizeof(extrabuf)) ? 2 : 1;
    const ssize_t n = ::readv(fd, vec, iovcnt);
    if (n < 0) {
        *saveErrno = errno;
    } else if (n <= writable) {
        // 说明Buffer 可写缓冲区就可以满足写入
        // vec[0] 有数据; vec[1] 没有数据
        writerIndex_ += n;
    } else {
        // 说明 vec[0] 有数据; vec[1] 也有数据
        writerIndex_ = buffer_.size();
        // 填充多余数据(n-writable)
        append(extrabuf, n-writable);
    }
    return n;
}

ssize_t Buffer::writeFd(int fd, int* saveErrno) {
    ssize_t n = ::write(fd, peek(), readableBytes());
    if (n < 0) {
        *saveErrno = errno;
    } else {
        retrieve(n);
    }
    return n;
}
