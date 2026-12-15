#include "SocketsOps.h"

#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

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



    }
}
