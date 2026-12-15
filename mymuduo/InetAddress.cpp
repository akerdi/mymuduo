#include "InetAddress.h"

#include <string.h>
#include <arpa/inet.h>

InetAddress::InetAddress(uint16_t port, std::string ip) {
    memset(&addr_, 0, sizeof(addr_));
    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr.s_addr) != 1) {
        perror("inet_pton");
        exit(1);
    }
}

std::string InetAddress::toIp() const {
    char buf[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &addr_.sin_addr.s_addr, buf, sizeof(buf)) == nullptr) {
        perror("inet_ntop");
        exit(1);
    }
    return buf;
}

uint16_t InetAddress::toPort() const {
    return ntohs(addr_.sin_port);
}

std::string InetAddress::toIpPort() const {
    char buf[INET_ADDRSTRLEN+1+6];
    sprintf(buf, "%s:%d", toIp().c_str(), toPort());
    return buf;
}
