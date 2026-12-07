/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Construct std::array<RegionType, N> with per-element indices (0 .. N-1).
 * RegionType must be constructible as RegionType(fw::Active* container, uint16_t index).
 * HSMN / naming for each slot is defined inside RegionType.
 ******************************************************************************/

#ifndef FW_REGION_ARRAY_H
#define FW_REGION_ARRAY_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace fw {

class Active;

// Pack expansion: constructs R(container, 0) .. R(container, N-1). Not for direct use;
// called from the MakeRegionArray(container) overload below via std::make_index_sequence<N>.
template <class R, std::size_t N, std::size_t... Indices>
std::array<R, N> MakeRegionArray(Active* container, std::index_sequence<Indices...>) {
  return std::array<R, N>{R(container, static_cast<uint16_t>(Indices))...};
}

// Call site entry point: MakeRegionArray<MyReg, kCount>(container).
template <class R, std::size_t N>
std::array<R, N> MakeRegionArray(Active* container) {
  return MakeRegionArray<R, N>(container, std::make_index_sequence<N>{});
}

}  // namespace fw

#endif  // FW_REGION_ARRAY_H