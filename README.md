# fshare

A lean, zero-dependency, peer-to-peer LAN file-sharing tool written in C++17 using raw POSIX sockets—built to move files cleanly between Linux machines and legacy Android/Termux devices.

> **Philosophy:** No clouds, no daemons, no frameworks—just raw bytes, POSIX syscalls, and a binary that gets out of your way the moment the transfer finishes.

---

## How It Works

`fshare` splits discovery and transfer across two lightweight protocols:

* **UDP Auto-Discovery (`PORT 9091`):** The sender broadcasts `FSHARE_PING` to `255.255.255.255` using `SO_BROADCAST`. The listening receiver replies with `FSHARE_PONG`, handing over its LAN IP automatically without needing manual DHCP lookups.
* **Multi-File TCP Batching (`PORT 9090`):** Once connected, the sender streams a 4-byte `file_count` followed by `[4B name_len][filename][8B file_size][raw bytes]` for every file over a single TCP session using big-endian network byte order (`htonl` / custom `hton64`) and `send_all`/`recv_all` framing loops.
* **Live Progress:** Tracks transfer speed (MB/s) and completion percentage via `CLOCK_MONOTONIC`, throttled to 100 ms intervals so terminal redraws do not bottleneck socket throughput.

---

## Advantages

* **Zero external dependencies:** Compiles with standard C++17 and POSIX headers only—no Boost, OpenSSL, or runtime frameworks.
* **Low-resource & 32-bit safe:** Uses fixed 64 KB stack buffers and `_FILE_OFFSET_BITS=64`, allowing large file transfers on constrained 32-bit ARMv7 hardware (such as older Android phones running Termux).
* **One-shot or interactive batching:** No background daemon eating RAM or battery when idle. After a batch completes, the receiver simply prompts to wait for another transfer or exit.
* **Resilient disk I/O:** Strips incoming paths down to `basename` only (preventing directory traversal) and automatically calls `unlink()` on incomplete files if the Wi-Fi drops mid-transfer.
* **Manual IP fallback:** Works seamlessly with `auto` discovery on home networks, or with a direct IP address on restricted Wi-Fi networks that block UDP broadcasts.

---

## Limitations

* **No encryption (LAN-only):** Traffic travels over raw TCP in cleartext. `fshare` is built for trusted local networks and personal hotspots—not public or untrusted Wi-Fi.
* **No transfer resume yet:** If a connection drops mid-file, the partial file is deleted and the transfer must be restarted from the beginning.
* **Flat files only:** Supports multiple files and shell wildcards (`*.jpg`), but does not recursively pack or recreate nested directory trees.
* **AP Isolation blocks `auto` mode:** Some hostel, campus, or public routers drop LAN broadcasts (`255.255.255.255`). On those networks, you must pass the receiver's IP manually.
* **Batch #2 discovery:** When choosing `y` at the `Wait for more?` prompt, the receiver loops back into TCP `accept()` rather than UDP discovery, so subsequent batches in the same session require the manual IP.

---

## Build

### Using CMake (Linux & Termux)

```bash
cmake -B build
cmake --build build -j

```

### Direct Compile (Fallback if CMake is unavailable)

```bash
g++ -O2 -Wall -Wextra -std=c++17 -D_FILE_OFFSET_BITS=64 -I. \
  fshare.cpp fshare_scan_engine.cpp fshare_udp_broadcast.cpp fshare_progress.cpp \
  -o fshare

```

*(Replace `g++` with `clang++` on Termux.)*

---

## Usage

**Start the receiver:**

```bash
./build/fshare recv [save_dir]

```

*(Defaults to the current directory `.` if `save_dir` is omitted.)*

**Send files using UDP auto-discovery:**

```bash
./build/fshare send auto file1.jpg file2.mp4 *.txt

```

**Send files to a specific IP:**

```bash
./build/fshare send 192.168.1.42 notes.txt archive.zip

```


