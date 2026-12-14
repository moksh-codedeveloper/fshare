#include <fshare_udp_broadcast.hpp>
namespace
{
    constexpr const char PING_MSG[] = "FSHARE_PING";
    constexpr const char PONG_MSG[] = "FSHARE_PONG";
}

void udp_receiver()
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        perror("SOCKET PROBLEM");
        return;
    }
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(DISCOVERY_PORT);
    if (bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(sockaddr_in)) < 0)
    {
        perror("udp bind");
        close(fd);
        return;
    }
    char buf[64]{};
    sockaddr_in peer{};
    socklen_t peer_len = sizeof(peer);
    ssize_t bytes_size_recvied = recvfrom(fd, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr *>(&peer), &peer_len);
    if (bytes_size_recvied < 0)
        return;
    if (strcmp(buf, PING_MSG) == 0)
    {
        sendto(fd, PONG_MSG, sizeof(PONG_MSG) - 1, 0, reinterpret_cast<sockaddr *>(&peer), peer_len);
    }
}

bool udp_sender(char *out_ip, size_t out_len, int timeout_ms)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
    {
        perror("udp socket");
        return false;
    }
    int bcast = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &bcast, sizeof(bcast)) < 0)
    {
        perror("setsockopt SO_BROADCAST");
        close(fd);
        return false;
    }

    sockaddr_in bcast_in{};
    bcast_in.sin_family = AF_INET;
    bcast_in.sin_addr.s_addr = INADDR_BROADCAST;
    bcast_in.sin_port = htons(DISCOVERY_PORT);
    if (sendto(fd, PING_MSG, sizeof(PING_MSG) - 1, 0, reinterpret_cast<sockaddr *>(&bcast_in), sizeof(bcast_in)) < 0)
    {
        perror("udp sendto error");
        close(fd);
        return false;
    }
    pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLIN;
    int ret = poll(&pfd, 1, timeout_ms);
    if (ret <= 0)
    {
        printf("The dedicated or intended device didn't came up online in the network");
        close(fd);
        return false;
    }
    char buf[64]{};
    sockaddr_in peer{};
    socklen_t peer_len = sizeof(peer);
    ssize_t n = recvfrom(fd, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr *>(&peer), &peer_len);
    if (n <= 0 || strcmp(buf, PONG_MSG) != 0)
    {
        return false;
    }
    return inet_ntop(AF_INET, &peer.sin_addr, out_ip, static_cast<socklen_t>(out_len)) != nullptr;
}
