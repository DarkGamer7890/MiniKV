#include "hash_table.hpp"
#include "test_util.hpp"

#include <string>

void test_basic_insert_and_find() {
    HashTable<std::string, std::string> ht;
    ht.insert("a", "1");
    ht.insert("b", "2");

    std::string out;
    CHECK(ht.find("a", out));
    CHECK_EQ(out, std::string("1"));
    CHECK(ht.find("b", out));
    CHECK_EQ(out, std::string("2"));
    CHECK(!ht.find("c", out));
}

void test_overwrite_existing_key() {
    HashTable<std::string, int> ht;
    ht.insert("x", 1);
    ht.insert("x", 2);

    int out = 0;
    CHECK(ht.find("x", out));
    CHECK_EQ(out, 2);
    CHECK_EQ(ht.size(), static_cast<size_t>(1));
}

void test_erase() {
    HashTable<std::string, int> ht;
    ht.insert("a", 1);
    CHECK(ht.erase("a"));
    CHECK(!ht.contains("a"));
    CHECK(!ht.erase("a")); // erasing twice should just fail cleanly
}

void test_resize_keeps_all_entries() {
    HashTable<int, int> ht(4); // start tiny so we force several resizes
    const int n = 500;
    for(int i = 0; i < n; ++i) {
        ht.insert(i, i * 10);
    }

    CHECK_EQ(ht.size(), static_cast<size_t>(n));
    for(int i = 0; i < n; ++i) {
        int out = 0;
        CHECK(ht.find(i, out));
        CHECK_EQ(out, i * 10);
    }
    // load factor should have stayed under control instead of piling
    // everything into a handful of buckets
    CHECK(ht.load_factor() < 1.0);
}

void test_for_each_visits_everything() {
    HashTable<std::string, int> ht;
    ht.insert("a", 1);
    ht.insert("b", 2);
    ht.insert("c", 3);

    int sum = 0;
    ht.for_each([&sum](const std::string&, int v){ sum += v; });
    CHECK_EQ(sum, 6);
}

int main() {
    test_basic_insert_and_find();
    test_overwrite_existing_key();
    test_erase();
    test_resize_keeps_all_entries();
    test_for_each_visits_everything();
    return report_and_exit();
}
