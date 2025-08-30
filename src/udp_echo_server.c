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
    int port = 9100;
    int rcv_kb = 256;
    int snd_kb = 256;

    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--port") && i+1<argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--rcvbuf") && i+1<argc) rcv_kb = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sndbuf") && i+1<argc) snd_kb = atoi(argv[++i]);
    }

    int fd = make_udp_socket((uint16_t)port, 1);
    if (fd < 0) die("udp socket");
    set_socket_buffers(fd, rcv_kb, snd_kb);

    printf("UDP echo server on %d (rcv=%dKB snd=%dKB)\n", port, rcv_kb, snd_kb);

    for (;;) {
        char buf[2048];
        struct sockaddr_in cli; socklen_t clilen = sizeof(cli);
        ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, (struct sockaddr*)&cli, &clilen);
        if (n < 0) {
            if (errno==EINTR) continue;
            continue;
        }
        sendto(fd, buf, n, 0, (struct sockaddr*)&cli, clilen);
    }
    return 0;
}
