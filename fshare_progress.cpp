#include <fshare_progress.hpp>

namespace
{
    double elapsed_sec(const timespec &from, const timespec &to)
    {
        return static_cast<double>(to.tv_sec - from.tv_sec) +
               static_cast<double>(to.tv_nsec - from.tv_nsec) * 1e-9;
    }

    void draw_bar(const char *label, uint64_t current, uint64_t total, double secs)
    {
        constexpr int BAR_WIDTH = 24;
        double pct = (total > 0) ? (static_cast<double>(current) * 100.0 / static_cast<double>(total)) : 100.0;
        if (pct > 100.0)
            pct = 100.0;

        int filled = static_cast<int>((pct / 100.0) * BAR_WIDTH);
        char bar[BAR_WIDTH + 1];
        for (int i = 0; i < BAR_WIDTH; ++i)
        {
            bar[i] = (i < filled) ? '#' : '-';
        }
        bar[BAR_WIDTH] = '\0';

        double mb_cur = static_cast<double>(current) / (1024.0 * 1024.0);
        double mb_tot = static_cast<double>(total) / (1024.0 * 1024.0);
        double speed = (secs > 0.001) ? (mb_cur / secs) : 0.0;

        std::printf("\r%-20.20s [%s] %5.1f%% | %6.2f MB/s | %.2f/%.2f MB",
                    label, bar, pct, speed, mb_cur, mb_tot);
        std::fflush(stdout);
    }
} // namespace

void TransferProgress::start(const char *file_label, uint64_t total)
{
    label = file_label;
    total_bytes = total;
    clock_gettime(CLOCK_MONOTONIC, &start_ts);
    last_draw_ts = start_ts;
    draw_bar(label, 0, total_bytes, 0.0);
}

void TransferProgress::update(uint64_t current_bytes)
{
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (elapsed_sec(last_draw_ts, now) < 0.1)
        return; // 100 ms throttle

    last_draw_ts = now;
    draw_bar(label, current_bytes, total_bytes, elapsed_sec(start_ts, now));
}

void TransferProgress::finish(uint64_t final_bytes)
{
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    draw_bar(label, final_bytes, total_bytes, elapsed_sec(start_ts, now));
    std::printf("\n");
}