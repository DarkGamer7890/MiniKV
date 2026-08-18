#include "kv_store.hpp"
#include "test_util.hpp"

void test_set_get() {
    KVStore store;
    store.set("name", "parth");

    std::string out;
    CHECK(store.get("name", out));
    CHECK_EQ(out, std::string("parth"));
}

void test_missing_key() {
    KVStore store;
    std::string out;
    CHECK(!store.get("nope", out));
    CHECK(!store.contains("nope"));
}

void test_remove() {
    KVStore store;
    store.set("k", "v");
    CHECK(store.remove("k"));
    CHECK(!store.contains("k"));
    CHECK(!store.remove("k")); // already gone
}

void test_overwrite() {
    KVStore store;
    store.set("k", "v1");
    store.set("k", "v2");

    std::string out;
    store.get("k", out);
    CHECK_EQ(out, std::string("v2"));
}

void test_size_tracks_across_shards() {
    KVStore store;
    // these keys should land in different shards, this is really just
    // checking size() sums correctly across all of them
    for(int i = 0; i < 100; ++i) {
        store.set("key" + std::to_string(i), "v");
    }
    CHECK_EQ(store.size(), static_cast<size_t>(100));
}

int main() {
    test_set_get();
    test_missing_key();
    test_remove();
    test_overwrite();
    test_size_tracks_across_shards();
    return report_and_exit();
}
