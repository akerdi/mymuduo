#pragma once

class noncopyable {
public:
    noncopyable(const noncopyable&) = delete;
    noncopyable& operator=(const noncopyable&) = delete;
    int age;
protected:
    noncopyable() = default;
    ~noncopyable() = default;
};
