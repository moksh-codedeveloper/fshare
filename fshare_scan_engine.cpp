#include <fshare_scan_engine.hpp>
#include <fshare_progress.hpp>

static uint64_t hton64(uint64_t v)
{
    uint32_t hi = htonl(static_cast<uint32_t>(v >> 32));
    uint32_t lo = htonl(static_cast<uint32_t>(v & 0xFFFFFFFFULL));
    return (static_cast<uint64_t>(lo) << 32) | hi;
}

static uint64_t ntoh64(uint64_t v) { return hton64(v); }

static bool send_all(int fd, const void *data, size_t len)
{
    const uint8_t *p = static_cast<const uint8_t *>(data);
    while (len > 0)
    {
        ssize_t n = send(fd, p, len, 0);
        if (n <= 0)
            return false;
        p += n;
        len -= static_cast<size_t>(n);
    }
    return true;
}

static bool recv_all(int fd, void *data, size_t len)
{
    uint8_t *p = static_cast<uint8_t *>(data);
    while (len > 0)
    {
        ssize_t n = recv(fd, p, len, 0);
        if (n <= 0)
            return false;
        p += n;
        len -= static_cast<size_t>(n);
    }
    return true;
}

static string basename_only(const string &path)
{
    size_t pos = path.find_last_of('/');
    return (pos == string::npos) ? path : path.substr(pos + 1);
}

int run_send(const char *ip, const vector<const char *> &filepaths)
{
    TransferProgress prog{};
    // Pre-check all files before opening a socket
    for (const char *path : filepaths)
    {
        struct stat st{};
        if (stat(path, &st) < 0 || !S_ISREG(st.st_mode))
        {
            fprintf(stderr, "Invalid or unreadable file: %s\n", path);
            return 1;
        }
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1)
    {
        fprintf(stderr, "Invalid IP: %s\n", ip);
        close(sock);
        return 1;
    }

    if (connect(sock, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
    {
        perror("connect");
        close(sock);
        return 1;
    }

    // Send total file count once for the batch
    uint32_t count_net = htonl(static_cast<uint32_t>(filepaths.size()));
    if (!send_all(sock, &count_net, sizeof(count_net)))
    {
        fprintf(stderr, "Failed to send file count\n");
        close(sock);
        return 1;
    }

    uint8_t buf[BUF_SIZE];
    for (const char *filepath : filepaths)
    {
        int file_fd = open(filepath, O_RDONLY);
        if (file_fd < 0)
        {
            perror("open");
            close(sock);
            return 1;
        }

        struct stat st{};
        if (fstat(file_fd, &st) < 0)
        {
            perror("fstat");
            close(file_fd);
            close(sock);
            return 1;
        }

        uint64_t fsize = static_cast<uint64_t>(st.st_size);
        string fname = basename_only(filepath);
        uint32_t name_len_net = htonl(static_cast<uint32_t>(fname.size()));
        uint64_t fsize_net = hton64(fsize);

        if (!send_all(sock, &name_len_net, sizeof(name_len_net)) ||
            !send_all(sock, fname.data(), fname.size()) ||
            !send_all(sock, &fsize_net, sizeof(fsize_net)))
        {
            fprintf(stderr, "Failed to send header for %s\n", fname.c_str());
            close(file_fd);
            close(sock);
            return 1;
        }

        prog.start(fname.c_str(), fsize);
        uint64_t sent = 0;
        while (sent < fsize)
        {
            ssize_t n = read(file_fd, buf, sizeof(buf));
            if (n <= 0)
                break;
            if (!send_all(sock, buf, static_cast<size_t>(n)))
            {
                fprintf(stderr, "\nTransfer interrupted on %s\n", fname.c_str());
                close(file_fd);
                close(sock);
                return 1;
            }
            sent += static_cast<uint64_t>(n);
            prog.update(sent);
        }
        prog.finish(sent);

        close(file_fd);
        printf("Sent %s (%llu bytes) -> %s:%u\n",
               fname.c_str(), static_cast<unsigned long long>(sent), ip, PORT);
    }

    close(sock);
    return 0;
}

int run_recv(const char *save_dir)
{
    TransferProgress prog{};
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(srv, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
    {
        perror("bind");
        close(srv);
        return 1;
    }
    if (listen(srv, 4) < 0)
    {
        perror("listen");
        close(srv);
        return 1;
    }

    printf("Listening on 0.0.0.0:%u -> saving to %s\n", PORT, save_dir);

    uint8_t buf[BUF_SIZE];
    while (true)
    {
        sockaddr_in cli{};
        socklen_t clen = sizeof(cli);
        int cfd = accept(srv, reinterpret_cast<sockaddr *>(&cli), &clen);
        if (cfd < 0)
            continue;

        uint32_t count_net = 0;
        if (!recv_all(cfd, &count_net, sizeof(count_net)))
        {
            close(cfd);
            continue;
        }
        uint32_t file_count = ntohl(count_net);
        uint32_t received_files = 0;
        for (uint32_t i = 0; i < file_count; ++i)
        {
            uint32_t name_len_net = 0;
            if (!recv_all(cfd, &name_len_net, sizeof(name_len_net)))
                break;

            uint32_t name_len = ntohl(name_len_net);
            if (name_len == 0 || name_len > 4096)
                break;

            string fname(name_len, '\0');
            uint64_t fsize_net = 0;
            if (!recv_all(cfd, &fname[0], name_len) ||
                !recv_all(cfd, &fsize_net, sizeof(fsize_net)))
            {
                break;
            }

            uint64_t fsize = ntoh64(fsize_net);
            string clean_name = basename_only(fname);
            string out_path = string(save_dir) + "/" + clean_name;

            int out_fd = open(out_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (out_fd < 0)
            {
                perror("open output");
                break;
            }
            prog.start(fname.c_str(), fsize);
            uint64_t remaining = fsize;
            while (remaining > 0)
            {
                size_t chunk = (remaining < sizeof(buf)) ? static_cast<size_t>(remaining) : sizeof(buf);
                ssize_t n = recv(cfd, buf, chunk, 0);
                if (n <= 0)
                    break;
                if (write(out_fd, buf, static_cast<size_t>(n)) != n)
                {
                    perror("\nwrite");
                    break;
                }
                remaining -= static_cast<uint64_t>(n);
                prog.update(fsize - remaining);
            }
            prog.finish(fsize - remaining);
            close(out_fd);

            if (remaining > 0)
            {
                fprintf(stderr, "Incomplete transfer for %s — removing partial file\n", out_path.c_str());
                unlink(out_path.c_str());
                break;
            }

            ++received_files;
            printf("[%u/%u] Received %s (%llu bytes)\n",
                   received_files, file_count, out_path.c_str(),
                   static_cast<unsigned long long>(fsize));
        }

        close(cfd);
        printf("Batch complete (%u/%u file(s)). Wait for more? [y/n]: ", received_files, file_count);
        char ans = 'n';
        if (scanf(" %c", &ans) != 1 || (ans != 'y' && ans != 'Y'))
        {
            break;
        }
    }

    close(srv);
    return 0;
}
