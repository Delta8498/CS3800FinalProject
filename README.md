# udplat - UDP Multicast Latency Testing Platform

A high-performance multicast UDP latency measurement tool supporting multiple I/O multiplexing backends (poll, epoll, io_uring).

## Features

- **Multiple I/O Backends**: Poll, epoll, and io_uring support for UDP multicast packet reception
- **Latency Measurement**: Precise nanosecond-level latency tracking with statistical analysis
- **Configurable Parameters**: Adjustable packet size, rate, count, and buffer sizes
- **Performance Metrics**: Min/max/average latency, standard deviation, and latency distribution buckets

## Building

### Basic Build

```bash
mkdir -p build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

### Building with io_uring Support

```bash
cd build
cmake -DCMAKE_BUILD_TYPE=Release -DWITH_URING=ON ..
make
```


## Usage

```bash
./udplat --mode <mode> --mc <multicast_addr> --port <port> --nic <interface> \
         --packet-count <count> --pps <rate> [--packet-size <size>] \
         [--sndbuf <bytes>] [--rcvbuf <bytes>]
```

### Parameters

| Parameter | Default | Description |
|-----------|---------|-------------|
| `--mode` | - | I/O mode: `poll`, `epoll`, or `io_uring` |
| `--mc` | - | Multicast group address (e.g., 232.0.0.92) |
| `--port` | - | UDP port number |
| `--nic` | - | Local network interface IP address |
| `--packet-count` | - | Number of packets to send/receive |
| `--pps` | - | Packets per second rate |
| `--packet-size` | 64-1368 | UDP payload size in bytes (clamped to valid range), 128 is default |
| `--sndbuf` | - | Send buffer size in bytes |
| `--rcvbuf` | - | Receive buffer size in bytes |

### Example

```bash
./udplat --mode poll --mc 232.0.0.92 --port 9200 --nic 192.168.8.3 \
         --packet-count 1000 --pps 500
```

This sends 1000 packets at 500 pps on multicast group 232.0.0.92:9200 via interface 192.168.8.3 and reports latency statistics using the poll I/O backend.

## Output

The tool reports:
- **Packets Received**: Count and percentage of received packets
- **Latency Statistics**: Min, average, max latency and standard deviation in nanoseconds
- **Latency Buckets**: Distribution of packets by latency ranges (<50µs, <100µs, <500µs, <1ms, >1ms)


## Prerequisites

- C++20 compatible compiler
- CMake 4.1+
- liburing development headers (if building with `--WITH_URING=ON`)
- Linux with multicast support

## Network Configuration

For proper multicast reception, ensure:
- `rp_filter` is disabled: `echo 0 | sudo tee /proc/sys/net/ipv4/conf/<interface>/rp_filter`
- The network interface supports multicast
- The multicast group is accessible on the specified interface
