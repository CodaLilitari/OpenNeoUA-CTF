// A free UDP port on this machine, for tests that open a host. Net::UdpOpen(0)
// also takes any free port, but does not tell which one it got.
#ifndef OPENNEOUA_TESTS_UDP_PORT_H
#define OPENNEOUA_TESTS_UDP_PORT_H

#include "../Data/src/netlib/udpsocket.h"
#include <chrono>
#include <cstdint>
#include <stdexcept>

inline uint16_t FreeUdpPort()
{
    static uint16_t next = static_cast<uint16_t>(
        20000 + std::chrono::steady_clock::now().time_since_epoch().count() / 1000 % 20000);
    for (int tries = 0; tries < 2000; ++tries)
    {
        const uint16_t port = next++;
        if (UDPsocket sock = Net::UdpOpen(port))
        {
            Net::UdpClose(sock);
            return port;
        }
    }
    throw std::runtime_error("no free UDP port");
}

#endif
