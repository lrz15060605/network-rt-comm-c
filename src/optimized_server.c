#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <netinet/tcp.h>

static void usage() {
    fprintf(stderr, "rt_optimized_server --port <p> --rcvbuf <KB> --sndbuf <KB> --backlog <N> --nodelay <0|1>\n");
}

int main(int argc, char** argv) {
    int port = 9000;
    int rcv_kb = 256;
    int snd_kb = 256;
    int backlog = 1024;
    int nodelay = 1;

    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--port") && i+1<argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--rcvbuf") && i+1<argc) rcv_kb = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sndbuf") && i+1<argc) snd_kb = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--backlog") && i+1<argc) backlog = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--nodelay") && i+1<argc) nodelay = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-h")) { usage(); return 0; }
    }

    int lfd = make_listen_socket((uint16_t)port, backlog, 1);
    if (lfd < 0) die("listen");
    set_socket_buffers(lfd, rcv_kb, snd_kb);

    printf("Optimized server listening on %d (rcv=%dKB snd=%dKB backlog=%d nodelay=%d)\n",
           port, rcv_kb, snd_kb, backlog, nodelay);

    int client_fds[FD_SETSIZE];
    memset(client_fds, -1, sizeof(client_fds));

    fd_set rfds;
    int fdmax = lfd;

    for (;;) {
        FD_ZERO(&rfds);
        FD_SET(lfd, &rfds);
        fdmax = lfd;
        for (int i=0;i<FD_SETSIZE;++i) {
            int fd = client_fds[i];
            if (fd >= 0) {
                FD_SET(fd, &rfds);
                if (fd > fdmax) fdmax = fd;
            }
        }
        int n = select(fdmax+1, &rfds, NULL, NULL, NULL);
        if (n < 0) {
            if (errno == EINTR) continue;
            die("select");
        }
        if (FD_ISSET(lfd, &rfds)) {
            for (;;) {
                struct sockaddr_in cli; socklen_t clilen=sizeof(cli);
                int cfd = accept(lfd, (struct sockaddr*)&cli, &clilen);
                if (cfd < 0) {
                    if (errno==EAGAIN || errno==EWOULDBLOCK) break;
                    if (errno==EINTR) continue;
                    die("accept");
                }
                set_nonblocking(cfd);
                set_socket_buffers(cfd, rcv_kb, snd_kb);
                if (nodelay) set_tcp_nodelay(cfd, 1);
                int inserted = 0;
                for (int i=0;i<FD_SETSIZE;++i) {
                    if (client_fds[i] < 0) { client_fds[i] = cfd; inserted=1; break; }
                }
                if (!inserted) close(cfd);
            }
        }
        for (int i=0;i<FD_SETSIZE;++i) {
            int fd = client_fds[i];
            if (fd < 0) continue;
            if (!FD_ISSET(fd, &rfds)) continue;
            char buf[4096];
            for (;;) {
                ssize_t r = recv(fd, buf, sizeof(buf), 0);
                if (r == 0) { close(fd); client_fds[i] = -1; break; }
                if (r < 0) {
                    if (errno==EINTR) continue;
                    if (errno==EAGAIN || errno==EWOULDBLOCK) break;
                    close(fd); client_fds[i] = -1; break;
                }
                ssize_t sent = 0;
                while (sent < r) {
                    ssize_t m = send(fd, buf+sent, r-sent, 0);
                    if (m < 0) {
                        if (errno==EINTR) continue;
                        if (errno==EAGAIN || errno==EWOULDBLOCK) break;
                        close(fd); client_fds[i] = -1; goto next_client;
                    }
                    sent += m;
                }
            }
            next_client: ;
        }
    }
    return 0;
}
