#pragma once
#include <cstddef>
#include <cstdint>
#include <arpa/inet.h>
#include <cstdio>
#include <cstring>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

constexpr uint16_t DISCOVERY_PORT = 9091;

// Receiver side
void udp_receiver();

// Sender side
bool udp_sender(char *out_ip, size_t out_len, int timeout_ms = 2000);