#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

static void usage() {
    fprintf(stderr, "rt_baseline_server --port <p>\n");
}

static void handle_client(int cfd) {
    char buf[4096];
    for (;;) {
        ssize_t n = recv(cfd, buf, sizeof(buf), 0);
        if (n == 0) break; // client closed
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        ssize_t sent = 0;
        while (sent < n) {
            ssize_t m = send(cfd, buf+sent, n-sent, 0);
            if (m < 0) {
                if (errno == EINTR) continue;
                goto out;
            }
            sent += m;
        }
    }
out:
    close(cfd);
}

int main(int argc, char** argv) {
    int port = 9001;
    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--port") && i+1<argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-h")) { usage(); return 0; }
    }
    int lfd = make_listen_socket((uint16_t)port, 128, 0);
    if (lfd < 0) die("listen");

    printf("Baseline server (blocking) listening on %d\n", port);
    for (;;) {
        struct sockaddr_in cli; socklen_t clilen=sizeof(cli);
        int cfd = accept(lfd, (struct sockaddr*)&cli, &clilen);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            die("accept");
        }
        handle_client(cfd);
    }
    return 0;
}
