#include "pow_links.hpp"
#include "sha3.hpp"

#include <cstdint>
#include <cstring>
#include <random>

const int kDataSize = 40;

typedef std::array<uint8_t, kDataSize> Data;

void hash(Hash& ans, const Data& in) {
    sha3_context c;
    sha3_Init256(&c);
    sha3_Update(&c, in.data(), in.size());
    const void *digest = sha3_Finalize(&c);
    memcpy(ans.data(), digest, 8);
}

Hash getTarget(int64 difficulty) {
    if (difficulty <= 0) {
        return Hash{};
    }

    // Compute x = 2^64 - floor(2^64 / difficulty) using portable 64-bit
    // unsigned arithmetic (supports 32-bit targets like Android armeabi-v7a
    // and MSVC where __int128_t is unavailable).
    // Casting difficulty to uint64_t is safe because difficulty > 0 above.
    uint64_t d = static_cast<uint64_t>(difficulty);
    uint64_t q = UINT64_MAX / d;
    uint64_t r = UINT64_MAX % d;
    if (r == d - 1) {
        q += 1;
    }
    uint64_t x = static_cast<uint64_t>(0) - q;

    Hash h;
    // set little endian encoding
    for (int i = 0; i < 8; i += 1) {
        h[i] = static_cast<uint8_t>((x >> (i * 8)) & 0xFF);
    }
    return h;
}

bool nextData(Data& d, int max_size) {
    for (int i = 0; i  < max_size; i += 1) {
        d[i] += 1;
        if (d[i] != 0) {
            return true;
        }
    }
    return false;
}

bool greater(const Hash& a, const Hash& b) {
    for (int i = 7; i >= 0; i -= 1) {
        if (a[i] == b[i]) {
            continue;
        }
        return a[i] > b[i];
    }
    return true;
}

Hash getRandomSeed() {
    std::random_device rd;
    std::uniform_int_distribution<int> dist(0, 255);
    Hash h;
    for (size_t i = 0; i < h.size(); i += 1) {
        h[i] = dist(rd);
    }
    return h;
}

Data getData(const Hash& entropy, const InHash& in) {
    Data d;
    for (size_t i = 0; i < entropy.size(); i += 1) {
        d[i] = entropy[i];
    }

    for (size_t i = 0; i < in.size(); i += 1) {
        d[i + entropy.size()] = in[i];
    }

    return d;
}

Hash dataToNonce(const Data& data) {
    Hash h;
    for (size_t i = 0; i < h.size(); i += 1) {
        h[i] = data[i];
    }
    return h;
}

Hash generate(const InHash& in, int64 difficulty) {
    auto target = getTarget(difficulty);
    auto entropy = getRandomSeed();
    auto data = getData(entropy, in);
    Hash h;
    while (true) {
        hash(h, data);
        
        if (greater(h, target)) {
            return dataToNonce(data);
        }

        if (!nextData(data, entropy.size())) {
            data = getData(getRandomSeed(), in);
        }
    }
}

Hash benchmark(int64 difficulty) {
    auto target = getTarget(difficulty);
    auto data = getData(Hash(), InHash());
    Hash h;
    while (true) {
        hash(h, data);
        
        if (greater(h, target)) {
            return dataToNonce(data);
        }

        if (!nextData(data, kOutSize)) {
            return Hash();
        }
    }
}
