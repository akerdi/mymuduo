#include <iostream>

#include "InetAddress.h"


void testInet() {
    InetAddress addr(18000, "127.0.0.1");
    std::string ipport = addr.toIpPort();
    const sockaddr_in* sockAddr = addr.getSockAddr();
    printf("sockaddr: %p - %s\n", sockAddr, ipport.c_str());
}

int main() {
    std::cout << "InetAddress test" << std::endl;

    testInet();

    return 0;
}
