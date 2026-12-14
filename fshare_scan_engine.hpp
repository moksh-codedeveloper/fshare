#define _FILE_OFFSET_BITS 64
#include <arpa/inet.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
using namespace std;

constexpr uint16_t PORT = 9090;
constexpr size_t BUF_SIZE = 65536;
int run_send(const char *ip, const vector<const char *> &filepaths);
int run_recv(const char *save_dir);