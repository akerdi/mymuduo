#pragma once

#include "TcpServer.h"

#include <atomic>

class TcpServerv2 : public TcpServer {
public:
    void start();

protected:

    std::atomic_int started_;

};
