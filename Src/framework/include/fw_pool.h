/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Generic tiered block pools. Payload is preceded by BlockHdr (tier only).
 * Event blocks use fw_evt_pool.h (separate OS block-pool registration).
 ******************************************************************************/

#ifndef FW_POOL_H
#define FW_POOL_H

#include "fw_os_pool.h"

#include <cstddef>
#include <cstdint>

namespace fw {
namespace pool {

enum class Tier : uint8_t {
  kSmall = 0,
  kMedium = 1,
  kLarge = 2,
  kXLarge = 3,
  kCount
};

// Prefix at the base of every pooled block (generic or event backing).
struct BlockHdr {
  uint8_t tier_;
  uint8_t reserved_[3]{};
};

static_assert(sizeof(BlockHdr) == 4U);

// Generic-tier payload capacity (bytes after BlockHdr).
constexpr size_t kPayloadBytes[static_cast<size_t>(Tier::kCount)] = {
    8, 16, 32, 1024,
};

constexpr size_t kBlockCount[static_cast<size_t>(Tier::kCount)] = {
    2, 2, 2, 0,
};

constexpr size_t BlockBytes(Tier tier) {
  return sizeof(BlockHdr) + kPayloadBytes[static_cast<size_t>(tier)];
}

namespace detail {

/** @brief Static storage size for a tier (1 byte placeholder when block_count is 0). */
template <size_t BlockCount, size_t BlockBytes>
constexpr size_t StorageBytes() {
  static_assert(BlockCount == 0U || BlockBytes > 0U, "block_bytes must be > 0 when block_count > 0");
  return BlockCount > 0U ? BlockCount * BlockBytes : 1U;
}

/**
 * @brief Selects a tier, allocates an OS block, and returns the payload region.
 * @param pool_id Block pool set from CreateBlockPool.
 * @param payload_bytes Required user bytes (excludes BlockHdr).
 * @param tier_payload_bytes Per-tier payload capacities (kPayloadBytes table).
 * @return Payload pointer (asserts on tier or OS failure in debug).
 */
void* AllocPayload(os::BlockPoolId pool_id, size_t payload_bytes, size_t const* tier_payload_bytes);

}  // namespace detail

inline BlockHdr* HdrFromPayload(void* payload) {
  return reinterpret_cast<BlockHdr*>(static_cast<uint8_t*>(payload) - sizeof(BlockHdr));
}

inline BlockHdr const* HdrFromPayload(void const* payload) {
  return HdrFromPayload(const_cast<void*>(payload));
}

inline void HdrInit(BlockHdr* hdr, Tier tier) {
  hdr->tier_ = static_cast<uint8_t>(tier);
  hdr->reserved_[0] = 0;
  hdr->reserved_[1] = 0;
  hdr->reserved_[2] = 0;
}

/**
 * @brief Creates generic block pools (skips tiers with zero block count).
 * @return False when the port cannot create a non-empty tier.
 */
bool Init();

/**
 * @brief Allocates a generic payload region of at least payload_bytes.
 * @param payload_bytes Required user bytes (excludes BlockHdr).
 * @return Payload pointer or nullptr when exhausted or tier unused.
 */
void* Alloc(size_t payload_bytes);

/**
 * @brief Returns a generic block to its tier pool.
 * @param payload Pointer returned by Alloc.
 */
void FreePayload(void* payload);

}  // namespace pool
}  // namespace fw

#endif  // FW_POOL_H