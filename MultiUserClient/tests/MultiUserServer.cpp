#include "VSServer2.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

int main(int argc, char **argv)
{
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? atoi(argv[2]) : 18021;
    VSServer2 server;
    const uint32_t application[] = {1, 2, 3, 4};
    if (port < 0 || port > 65535)
        return 1;
    if (!(argc == 5 ? server.StartSecure(host, (uint16_t)port, 256, argv[3], argv[4], application)
                    : server.Start(host, (uint16_t)port, 256, false)))
        return 1;
    printf("Listening %u\n", (unsigned)server.GetPort());
    fflush(stdout);
    while (server.Running())
    {
        server.Process();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
