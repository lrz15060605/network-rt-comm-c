#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

typedef struct {
    const char* host;
    int port;
    int messages;
    int size;
    int interval_ms;
    uint64_t total_rtt_us;
    uint64_t worst_rtt_us;
    uint64_t msgs_ok;
} client_cfg_t;

static void* client_run(void* arg) {
    client_cfg_t* c = (client_cfg_t*)arg;

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) pthread_exit(NULL);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(c->port);
    inet_pton(AF_INET, c->host, &addr.sin_addr);

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(fd);
        pthread_exit(NULL);
    }

    char* buf = (char*)malloc(c->size);
    memset(buf, 'A', c->size);

    for (int i=0; i<c->messages; ++i) {
        uint64_t s = now_us();
        ssize_t n = send(fd, buf, c->size, 0);
        if (n != c->size) break;
        ssize_t recvd = 0;
        while (recvd < n) {
            ssize_t r = recv(fd, buf+recvd, n-recvd, 0);
            if (r <= 0) goto out;
            recvd += r;
        }
        uint64_t e = now_us();
        uint64_t rtt = e - s;
        c->total_rtt_us += rtt;
        if (rtt > c->worst_rtt_us) c->worst_rtt_us = rtt;
        c->msgs_ok += 1;
        if (c->interval_ms > 0) usleep(c->interval_ms * 1000);
    }
out:
    free(buf);
    close(fd);
    pthread_exit(NULL);
}

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 9000;
    int clients = 100;
    int messages = 100;
    int size = 32;
    int interval_ms = 0;

    for (int i=1; i<argc; ++i) {
        if (!strcmp(argv[i], "--host") && i+1<argc) host = argv[++i];
        else if (!strcmp(argv[i], "--port") && i+1<argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--clients") && i+1<argc) clients = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--messages") && i+1<argc) messages = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--size") && i+1<argc) size = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--interval_ms") && i+1<argc) interval_ms = atoi(argv[++i]);
    }

    pthread_t* th = (pthread_t*)calloc(clients, sizeof(pthread_t));
    client_cfg_t* cfg = (client_cfg_t*)calloc(clients, sizeof(client_cfg_t));

    uint64_t start = now_us();

    for (int i=0; i<clients; ++i) {
        cfg[i].host = host;
        cfg[i].port = port;
        cfg[i].messages = messages;
        cfg[i].size = size;
        cfg[i].interval_ms = interval_ms;
        cfg[i].total_rtt_us = 0;
        cfg[i].worst_rtt_us = 0;
        cfg[i].msgs_ok = 0;
        pthread_create(&th[i], NULL, client_run, &cfg[i]);
    }

    uint64_t total_msgs = 0;
    uint64_t total_rtt = 0;
    uint64_t worst_rtt = 0;

    for (int i=0; i<clients; ++i) {
        pthread_join(th[i], NULL);
        total_msgs += cfg[i].msgs_ok;
        total_rtt  += cfg[i].total_rtt_us;
        if (cfg[i].worst_rtt_us > worst_rtt) worst_rtt = cfg[i].worst_rtt_us;
    }

    uint64_t end = now_us();
    double sec = (end - start) / 1e6;
    double avg_rtt_ms = (total_msgs ? (total_rtt / (double)total_msgs) / 1000.0 : 0.0);
    double thr_msgs_sec = (sec > 0) ? (total_msgs / sec) : 0.0;

    printf("Clients=%d, Messages/client=%d, Payload=%d bytes\n", clients, messages, size);
    printf("Total messages: %llu\n", (unsigned long long)total_msgs);
    printf("Avg RTT: %.3f ms, Worst RTT: %.3f ms\n", avg_rtt_ms, worst_rtt/1000.0);
    printf("Throughput: %.0f msgs/sec\n", thr_msgs_sec);

    free(th); free(cfg);
    return 0;
}
