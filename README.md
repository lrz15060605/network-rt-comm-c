# Real-Time Communication Efficiency (C)

Demonstrates how to reduce latency and improve scalability in real-time TCP/UDP systems:
- Event-driven TCP (`select()`, non-blocking I/O)
- Tuned socket buffers
- UDP echo/ping for low-latency

## Build
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

Binaries

rt_baseline_server — blocking TCP echo server

rt_optimized_server — event-driven TCP server

rt_client_load — load generator (multi-client RTT & throughput)

udp_echo_server / udp_ping — UDP tools


---


