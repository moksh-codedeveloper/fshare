#include <fshare_scan_engine.hpp>
#include <fshare_udp_broadcast.hpp>

int main(int argc, char *argv[])
{
    if (argc >= 4 && std::strcmp(argv[1], "send") == 0)
    {
        std::vector<const char *> files;
        files.reserve(static_cast<size_t>(argc - 3));
        for (int i = 3; i < argc; ++i)
        {
            files.push_back(argv[i]);
        }

        const char *target_ip = argv[2];
        char discovered_ip[64]{};

        if (std::strcmp(target_ip, "auto") == 0)
        {
            if (!udp_sender(discovered_ip, sizeof(discovered_ip)))
            {
                std::fprintf(stderr, "Discovery failed. Try passing the target IP directly.\n");
                return 1;
            }
            std::printf("Discovered peer at %s\n", discovered_ip);
            target_ip = discovered_ip;
        }

        return run_send(target_ip, files);
    }

    if ((argc == 2 || argc == 3) && std::strcmp(argv[1], "recv") == 0)
    {
        const char *save_dir = (argc == 3) ? argv[2] : ".";
        udp_receiver();
        return run_recv(save_dir);
    }

    std::fprintf(stderr,
                 "Usage:\n"
                 "  %s recv [save_dir]\n"
                 "  %s send <target_ip|auto> <file1> [file2 ...]\n",
                 argv[0], argv[0]);
    return 1;
}