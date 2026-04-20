#pragma once

#include <algorithm> // swap
#include <cstddef>   // size_t
#include <cstdlib>   // para rand()
#include <vector>

namespace ils::random {

// --------------------- my_shuffle ---------------------
template <typename T> void my_shuffle(std::vector<T> &vec) {
  for (size_t i = vec.size() - 1; i > 0; --i) {
    size_t j = rand() % (i + 1);
    std::swap(vec[i], vec[j]);
  }
}

inline void my_shuffle(std::vector<int> &vec) {
  for (size_t i = vec.size() - 1; i > 0; --i) {
    size_t j = rand() % (i + 1);
    std::swap(vec[i], vec[j]);
  }
}

inline void my_shuffle(std::vector<int> &vec, size_t k) {
  for (size_t i = k - 1; i > 0; --i) {
    size_t j = rand() % (i + 1);
    std::swap(vec[i], vec[j]);
  }
}

// --------------------- random_vec_up_to_b ---------------------
inline void random_vec_up_to_b(std::vector<bool> &vec, int budget) {
  vec.assign(vec.size(), false);
  for (int i = 0; i < budget && i < static_cast<int>(vec.size()); i++) {
    vec[i] = true;
  }
  my_shuffle(vec);
}

// --------------------- random_vec ---------------------
template <typename T> void random_vec(std::vector<T> &vec, T max_value) {
  for (size_t i = 0; i < vec.size(); i++) {
    vec[i] = rand() % max_value;
  }
}

template <> inline void random_vec<bool>(std::vector<bool> &vec, bool) {
  for (size_t i = 0; i < vec.size(); i++) {
    vec[i] = rand() % 2;
  }
}

} // namespace ils::random
