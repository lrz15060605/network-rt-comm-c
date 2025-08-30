#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

int  set_nonblocking(int fd);
int  set_tcp_nodelay(int fd, int on);
int  set_socket_buffers(int fd, int rcv_kb, int snd_kb);
int  make_listen_socket(uint16_t port, int backlog, int nonblock);
int  make_udp_socket(uint16_t port, int nonblock);

uint64_t now_us(void);            // monotonic microseconds
uint64_t wallclock_ms(void);      // wall clock milliseconds

void die(const char* msg);
