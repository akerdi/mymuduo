#pragma once

#include <sys/socket.h>


namespace mymuduo {
    namespace sockets {
int createNonblockingOrDie(sa_family_t family);
int createEventFd();
    }
}


