#pragma once

#include <type_traits>
#include <utility>

namespace ils::detail {

// -------------------------------------------------
// get_total_cost()
// -------------------------------------------------
template <typename, typename = std::void_t<>>
struct has_get_total_cost : std::false_type {};

template <typename T>
struct has_get_total_cost<
    T, std::void_t<decltype(std::declval<T &>().get_total_cost())>>
    : std::true_type {};

template <typename T>
inline constexpr bool has_get_total_cost_v = has_get_total_cost<T>::value;

// -------------------------------------------------
// get_hash()
// -------------------------------------------------
template <typename, typename = std::void_t<>>
struct has_get_hash : std::false_type {};

template <typename T>
struct has_get_hash<T, std::void_t<decltype(std::declval<T &>().get_hash())>>
    : std::true_type {};

template <typename T>
inline constexpr bool has_get_hash_v = has_get_hash<T>::value;

} // namespace ils::detail