#pragma once

#include <functional>

namespace ils {
struct MoveKey {
  size_t hash_1, hash_2;

  MoveKey(size_t hash_1, size_t hash_2) : hash_1(hash_1), hash_2(hash_2) {}

  bool operator==(const MoveKey &other) const {
    return hash_1 == other.hash_1 && hash_2 == other.hash_2;
  }

  friend bool operator<(const MoveKey &l, const MoveKey &r) {
    return std::tie(l.hash_1, l.hash_2) < std::tie(r.hash_1, r.hash_2);
  }
};

} // namespace ils

namespace std {
template <> struct hash<ils::MoveKey> {
  size_t operator()(const ils::MoveKey &key) const {
    size_t h1 = hash<size_t>()(key.hash_1);
    size_t h2 = hash<size_t>()(key.hash_2);

    // Combine the two hashes using a robust technique (inspired by Boost)
    size_t seed = h1;
    seed ^= h2 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    return seed;
  }
};

} // namespace std