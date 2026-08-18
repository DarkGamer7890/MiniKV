# Architecture

```
Client / CLI
     |  TCP
     v
Network Server (POSIX sockets, accept loop)
     |
     v
Thread Pool (fixed workers, one job per connection line)
     |
     v
KVStore (16 shards, each with its own mutex + hash table)
     |
     +--> WAL (append-only log, replayed on startup)
     +--> MMapStore (optional snapshot, mmap-backed)
```

## Why sharding instead of one global lock

A single `std::mutex` around the whole table means every SET/GET from
every connection serializes on that one lock, no matter how many CPU
cores are available. Splitting the key space into 16 independent shards
(each with its own hash table and mutex) means two threads touching
different shards never block each other. `std::hash<std::string>{}(key) %
16` picks the shard, so distribution should be roughly even for typical
key sets.

Downsides worth knowing for an interview: `size()` and any
cross-shard operation have to lock every shard in turn, and there's no
way to do an atomic multi-key transaction without locking multiple
shards (and being careful about lock ordering to avoid deadlock, which
this project deliberately avoids by never holding more than one shard
lock at a time).

## Why a custom hash table on top of std::unordered_map

The `KVStore` doesn't use `std::unordered_map` directly, it uses a
hand-rolled `HashTable<K, V>` (separate chaining, doubles capacity and
rehashes once load factor passes 0.75). The point isn't that this beats
the STL implementation, it's understanding what's actually happening on
insert/lookup/resize instead of treating it as a black box.

## Write-ahead log vs mmap snapshot

Two different persistence strategies are implemented on purpose, to be
able to talk about the tradeoff:

- **WAL** (`wal.hpp` / `wal.cpp`): every mutation is appended to a log
  file before it touches memory. Recovery replays the whole file from
  the start. Simple and durable, but the file grows without bound and
  replay gets slower the longer the server has been running.
- **mmap snapshot** (`mmap_store.hpp` / `mmap_store.cpp`): dumps the
  entire current state to a file mapped into memory with `mmap()`,
  loaded back the same way. Fast to load (no per-op replay), but you
  lose anything written after the last snapshot if the process dies.

A real system would combine both: periodic mmap snapshots plus a WAL
that only needs to cover the time since the last snapshot. This project
keeps them separate so each one is easier to reason about on its own.

## Command protocol

Line based, one command per line, response on the following line:

```
SET <key> <value>   -> OK
GET <key>           -> <value> | (nil)
DELETE <key>        -> OK | (nil)
EXISTS <key>        -> 1 | 0
```

Keys and values can't contain whitespace with this protocol, that's a
deliberate simplification, not an oversight.
