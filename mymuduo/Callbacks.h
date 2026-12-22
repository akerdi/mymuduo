#pragma once

#include <functional>
#include <memory>

#include "Timestamp.h"

class TcpConnection;
using TcpConnectionPtr = std::shared_ptr<TcpConnection>;

namespace mymuduo {
    namespace Callbacks {

using EventCallback = std::function<void()>;
using ReadEventCallback = std::function<void(Timestamp)>;


using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
using CloseCallback = std::function<void(const TcpConnectionPtr&)>;
using MessageCallback = std::function<
        void(const TcpConnectionPtr&,
            std::string& buffer,
            Timestamp
        )
    >;




    }
}

