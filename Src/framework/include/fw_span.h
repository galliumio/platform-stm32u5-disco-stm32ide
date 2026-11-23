/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_SPAN_H
#define FW_SPAN_H

#include <array>
#include <cstddef>

namespace fw {

// Non-owning view over a buffer for stack and queue port params.
template <typename T>
class Span {
 public:
  constexpr Span() noexcept : data_(nullptr), size_(0) {}
  constexpr Span(T* data, size_t size) noexcept : data_(data), size_(size) {}

  template <size_t N>
  constexpr Span(T (&arr)[N]) noexcept : data_(arr), size_(N) {}

  template <size_t N>
  constexpr Span(std::array<T, N>& arr) noexcept : data_(arr.data()), size_(N) {}

  template <size_t N>
  constexpr Span(std::array<T, N> const& arr) noexcept : data_(arr.data()), size_(N) {}

  constexpr T* data() const noexcept { return data_; }
  constexpr size_t size() const noexcept { return size_; }
  constexpr bool empty() const noexcept { return size_ == 0; }

 private:
  T* data_;
  size_t size_;
};

// Builds a Span over a mutable std::array.
template <typename T, size_t N>
constexpr Span<T> MakeSpan(std::array<T, N>& arr) noexcept {
  return Span<T>(arr);
}

// Builds a Span over a const std::array.
template <typename T, size_t N>
constexpr Span<T> MakeSpan(std::array<T, N> const& arr) noexcept {
  return Span<T>(arr);
}

}  // namespace fw

#endif  // FW_SPAN_H