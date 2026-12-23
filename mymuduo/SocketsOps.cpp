#include "SocketsOps.h"
#include "Logger.h"

#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/eventfd.h>

namespace mymuduo {
    namespace sockets {


int createNonblockingOrDie(sa_family_t family) {
    int sockfd = socket(family, SOCK_STREAM | SOCK_NONBLOCK |SOCK_CLOEXEC, IPPROTO_TCP);
    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }
    return sockfd;
}

int createEventFd() {
    int evtFd = eventfd(0, EFD_NONBLOCK|EFD_CLOEXEC);
    if (evtFd < 0) {
        LOG_FATAL("eventfd error: %d", errno);
    }
    return evtFd;
}



    }
}
