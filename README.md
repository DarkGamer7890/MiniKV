# MiniKV

A small Redis-like in-memory key-value store, written from scratch in
C++17. Built this mainly to have something concrete to talk about that
covers networking, concurrency, and data structures instead of just
another CRUD app.

```
Client / CLI
     |  TCP
     v
Network Server (POSIX sockets)
     |
     v
Concurrent KV Store (sharded hash tables)
     |
     v
Persistence (WAL / mmap snapshot)
```

## Features

- Custom hash table (separate chaining, resizing, load factor tracking)
  instead of leaning on `std::unordered_map`
- Raw POSIX socket TCP server (`socket`/`bind`/`listen`/`accept`)
- Fixed size thread pool, one connection handled per worker job
- Sharded locking (16 shards, each with its own mutex) instead of one
  global lock, so unrelated keys don't contend
- Write-ahead log for crash recovery, replayed on startup
- Optional mmap-backed snapshot persistence
- Benchmark harness comparing throughput/latency at 1/2/4/8 threads
- Unit + concurrency tests, clean under `-fsanitize=address,undefined`

## Building

Needs CMake 3.16+ and a C++17 compiler.

```bash
mkdir build && cd build
cmake ..
make -j
```

## Running

Start the server:

```bash
$ ./minikv_server --port 8080
loading wal from minikv.log
store has 0 keys after replay
MiniKV server listening on :8080
```

Flags: `--port N` (default 8080), `--wal path` (default `minikv.log`),
`--threads N` (default 4 worker threads).

In another terminal:

```bash
$ ./minikv_client 127.0.0.1 8080
connected to 127.0.0.1:8080, type commands (SET/GET/DELETE/EXISTS), 'quit' to exit
SET name XXXX
OK
GET name
XXXX
DELETE name
OK
GET name
(nil)
```

Kill the server (Ctrl+C) and start it again pointing at the same
`--wal` file — it replays the log and your data is back.

## Testing

```bash
cd build
ctest --output-on-failure
```

or run the binaries directly:

```bash
./test_hash_table
./test_kv_store
./test_concurrency
```

## Benchmarking

```bash
./benchmark            # 250k ops per thread per phase, default
./benchmark 500000      # override ops per thread
```

<!-- ```
threads   ops/sec           avg lat (us)    p99 lat (us)
1         4722403           0.14            0.25
2         4783531           0.27            0.25
4         4719386           0.58            0.29
8         4667496           1.35            0.29
``` -->

<!-- ## Debugging

Build a debug binary and step through with gdb:

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j
gdb ./minikv_server
(gdb) break Server::handle_command
(gdb) run --port 8080
```

For CPU profiling on Linux, `perf record -g ./benchmark && perf report`
works against the benchmark binary since it doesn't need a client to
drive load. -->

<!-- ## Project layout

```
MiniKV/
├── include/          headers: kv_store, hash_table, thread_pool, server,
│                      client, wal, mmap_store
├── src/               implementations + server/client entry points
├── tests/             unit tests for the hash table, kv store, and
│                      concurrency behavior (no external test framework)
├── benchmark/         throughput/latency benchmark
tradeoffs
├── CMakeLists.txt
└── README.md
```

`kv_store.hpp` and `thread_pool.hpp` are header-only (templates and
small enough that a separate .cpp wasn't worth it), everything else has
a matching .cpp under `src/`. -->

<!-- ## Known limitations

- Protocol is line based with space-separated tokens, so keys/values
  can't contain whitespace
- WAL grows forever, there's no compaction (the mmap snapshot is meant
  to be the answer to that, but nothing wires them together
  automatically yet)
- No replication, no auth, single node only -->
