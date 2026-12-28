#pragma once

#include "noncopyable.h"

#include <vector>
#include <string>
#include <algorithm>

//  -----------------------------
//  prependable|readable|writable

class Buffer : noncopyable {

public:
    static const size_t kCheapPrepend = 8, kInitialSize = 1024;

    explicit Buffer(size_t initialSize = kInitialSize)
        : buffer_(kCheapPrepend + initialSize)
        , readerIndex_(kCheapPrepend)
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
    void retrieveAll() {
        writerIndex_ = readerIndex_ = kCheapPrepend;
    }
    std::string retrieveAllAsString() {
        return retrieveAsString(readableBytes());
    }
    std::string retrieveAsString(size_t len) {
        // 将数据从缓冲区拿出来
        std::string result(peek(), len);
        // readerIndex_ 复位(将|readerIndex_ -> len|xxx  往前移动memmove)
        retrieve(len);
        return result;
    }

    ssize_t readFd(int fd, int* saveErrno);
    ssize_t writeFd(int fd, int* saveErrno);
    void append(const char* data, size_t len) {
        ensureWritableBytes(len);
        std::copy(data, data + len, beginWrite());
        writerIndex_ += len;
    }


private:

    // buffer_.size() - writerIndex_ 对比 len
    // 小于, 直接写;
    // 大于, 需要扩容
    void ensureWritableBytes(size_t len) {
        if (writableBytes() < len) {
            makeSpace(len);
        }
    }
    void makeSpace(size_t len) {
        /*  |0          |->readerIndex_           |->writerIndex_     size_
            |prepend    |         readable        |writable         |
            prependableBytes() = readerIndex_ (prepend + 已经读掉的)
            readableBytes() = writerIndex_ - readerIndex_ (有效未读数据, 不能操作)
            writableBytes() = size_ - writerIndex_ (末尾线程的空位)
        */
        if (writableBytes() + prependableBytes() >= len+kCheapPrepend) {
            // 这里表示所有可写的空间|0->readerIndex_| 以及 |writerIndex_ -> end| 能够写入(>=) (len+kCheapPrepend)
            // 则摆弄空间
            size_t readable = readableBytes();
            std::copy(
                begin() + readerIndex_,
                begin() + writerIndex_,
                begin() + kCheapPrepend
            );
            readerIndex_ = kCheapPrepend;
            writerIndex_ = readerIndex_ + readable;
        } else {
            // 否则扩大空间, 这样可写空间也变大了
            // 直接扩容 writerIndex_ + len
            buffer_.resize(writerIndex_ + len);
        }
    }


    char* beginWrite() {
        return begin() + writerIndex_;
    }
    const char* beginWrite() const {
        return begin() + writerIndex_;
    }

    char* begin() {
        return buffer_.data();
    }
    const char* begin() const {
        return buffer_.data();
    }

    std::vector<char> buffer_;
    size_t readerIndex_, writerIndex_;

};

