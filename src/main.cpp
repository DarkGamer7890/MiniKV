#include <iostream>
#include "../include/kv_store.hpp"

int main() {
    KVStore db;

    db.set("name", "Parth");
    db.set("city", "Delhi");

    std::cout << db.get("name") << '\n';
    std::cout << db.get("city") << '\n';

    std::cout << std::boolalpha;
    std::cout << db.contains("name") << '\n';

    db.remove("city");

    std::cout << db.contains("city") << '\n';

    return 0;
}