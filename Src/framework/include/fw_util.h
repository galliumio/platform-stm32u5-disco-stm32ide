/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_UTIL_H
#define FW_UTIL_H

#ifdef __cplusplus

#include <type_traits>

namespace fw {

template <typename T>
constexpr T Max(T value) {
  return value;
}

template <typename T, typename... Ts>
constexpr std::common_type_t<T, Ts...> Max(T first, Ts... rest) {
  using R = std::common_type_t<T, Ts...>;
  R m = static_cast<R>(first);
  ((m = static_cast<R>(rest) > m ? static_cast<R>(rest) : m), ...);
  return m;
}

}  // namespace fw

#endif  // __cplusplus

#endif  // FW_UTIL_H