#pragma once
#include <cstdint>
#include <ctime>
#include <cstdio>

struct TransferProgress
{
    uint64_t total_bytes;
    timespec start_ts;
    timespec last_draw_ts;
    const char *label;

    void start(const char *file_label, uint64_t total);
    void update(uint64_t current_bytes);
    void finish(uint64_t final_bytes);
};
