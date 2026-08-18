#pragma once

#include <string>

class KVStore;

// alternative to the WAL: instead of replaying a log of every operation,
// this dumps the whole store to a file and maps it into memory with
// mmap(). good for taking periodic snapshots so the WAL doesn't grow
// forever, and it's a nice excuse to actually touch the mmap() syscall
// instead of just reading about it.
//
// snapshot format is plain text, one "key value" pair per line, same
// limitation as the WAL about spaces in values.
class MMapStore {
public:
    // writes store's contents to path using a memory mapped file. grows
    // the file to fit first, writes into the mapping, then syncs and
    // unmaps.
    static bool save(const KVStore& store, const std::string& path);

    // maps path into memory and loads every key/value pair into store.
    // returns false if the file doesn't exist, which just means there's
    // no snapshot yet and that's fine.
    static bool load(KVStore& store, const std::string& path);
};
