#include "stringhash.hpp"

uint32_t stringhash(const string& name, int table_size) {
    uint32_t h = 5381;
    for (unsigned char c : name) {
        h = (h << 27) | (h >> 5);
        h ^= c;
    }
    h ^= (h >> 16);
    h *= 0x31337421;
    h ^= (h >> 13);
    return (h * (uint64_t)table_size) >> 32;
}