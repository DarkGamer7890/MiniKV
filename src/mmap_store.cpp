#include "mmap_store.hpp"
#include "kv_store.hpp"

#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <sstream>
#include <cstring>
#include <iostream>
#include <vector>

bool MMapStore::save(const KVStore& store, const std::string& path) {
    // build the whole snapshot in memory first so we know exactly how
    // big the file needs to be before we mmap it
    std::ostringstream buf;
    store.for_each([&buf](const std::string& k, const std::string& v) {
        buf << k << " " << v << "\n";
    });
    std::string data = buf.str();

    int fd = open(path.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644);
    if(fd < 0) {
        std::cerr << "mmap_store: could not open " << path << " for writing\n";
        return false;
    }

    if(data.empty()) {
        // ftruncate to 0 is enough, nothing to map
        close(fd);
        return true;
    }

    if(ftruncate(fd, static_cast<off_t>(data.size())) != 0) {
        std::cerr << "mmap_store: ftruncate failed\n";
        close(fd);
        return false;
    }

    void* mapped = mmap(nullptr, data.size(), PROT_WRITE, MAP_SHARED, fd, 0);
    if(mapped == MAP_FAILED) {
        std::cerr << "mmap_store: mmap failed\n";
        close(fd);
        return false;
    }

    std::memcpy(mapped, data.data(), data.size());
    msync(mapped, data.size(), MS_SYNC);
    munmap(mapped, data.size());
    close(fd);
    return true;
}

bool MMapStore::load(KVStore& store, const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY);
    if(fd < 0) return false;

    struct stat st;
    if(fstat(fd, &st) != 0 || st.st_size == 0) {
        close(fd);
        return st.st_size == 0; // empty snapshot is not an error
    }

    void* mapped = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if(mapped == MAP_FAILED) {
        std::cerr << "mmap_store: mmap failed on load\n";
        return false;
    }

    const char* start = static_cast<const char*>(mapped);
    std::string contents(start, st.st_size);
    munmap(mapped, st.st_size);

    std::istringstream in(contents);
    std::string line;
    size_t loaded = 0;
    while(std::getline(in, line)) {
        if(line.empty()) continue;
        std::istringstream iss(line);
        std::string key, value;
        iss >> key >> value;
        if(!key.empty()) {
            store.set(key, value);
            ++loaded;
        }
    }

    std::cerr << "loaded " << loaded << " keys from mmap snapshot " << path << "\n";
    return true;
}
