#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 9100;
    int count = 1000;
    int size = 32;

    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--host") && i+1<argc) host = argv[++i];
        else if (!strcmp(argv[i], "--port") && i+1<argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--count") && i+1<argc) count = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--size") && i+1<argc) size = atoi(argv[++i]);
    }

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) die("socket");

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &addr.sin_addr);

    char* buf = (char*)malloc(size);
    memset(buf, 'U', size);

    uint64_t total_rtt = 0, worst_rtt = 0, ok = 0;

    for (int i=0; i<count; ++i) {
        uint64_t s = now_us();
        sendto(fd, buf, size, 0, (struct sockaddr*)&addr, sizeof(addr));
        struct sockaddr_in from; socklen_t flen = sizeof(from);
        ssize_t r = recvfrom(fd, buf, size, 0, (struct sockaddr*)&from, &flen);
        if (r != size) continue;
        uint64_t e = now_us();
        uint64_t rtt = e - s;
        total_rtt += rtt;
        if (rtt > worst_rtt) worst_rtt = rtt;
        ok++;
        usleep(1000);
    }

    double avg_ms = ok ? (total_rtt / (double)ok) / 1000.0 : 0.0;
    printf("Sent=%d, Received=%llu, Avg RTT=%.3f ms, Worst=%.3f ms\n",
           count, (unsigned long long)ok, avg_ms, worst_rtt/1000.0);

    free(buf);
    close(fd);
    return 0;
}
