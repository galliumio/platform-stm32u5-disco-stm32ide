/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Packed 16 bit event id layout.
 * bits 15..8 carry HSMN. bits 7..0 carry category tag and index.
 * Timer, private, and interface bands use different low byte layouts.
 ******************************************************************************/

#ifndef FW_DEF_H
#define FW_DEF_H

#include "fw_macro.h"

#include <cstddef>
#include <cstdint>

namespace fw {

constexpr int kHsmnBitSize = 8;
constexpr uint32_t kHsmnBitMask = BIT_MASK_OF_SIZE(kHsmnBitSize);

using Hsmn = uint8_t;

constexpr Hsmn kHsmnUndef = 0;
constexpr size_t kMaxHsmCount = 64;

constexpr int kEvtIdLowBitSize = 8;
constexpr uint32_t kEvtIdLowBitMask = BIT_MASK_OF_SIZE(kEvtIdLowBitSize);

constexpr int kEvtPrivateTagBit = kEvtIdLowBitSize - 2;
constexpr int kEvtInterfaceTagBit = kEvtIdLowBitSize - 1;

constexpr uint16_t TimerEvtStart(Hsmn hsmn) {
  return static_cast<uint16_t>(BIT_DEF(hsmn, kHsmnBitMask, kEvtIdLowBitSize));
}

constexpr uint16_t PrivateEvtStart(Hsmn hsmn) {
  return static_cast<uint16_t>(BIT_SET(TimerEvtStart(hsmn), 0x1U, kEvtPrivateTagBit));
}

constexpr uint16_t InterfaceEvtStart(Hsmn hsmn) {
  return static_cast<uint16_t>(BIT_SET(TimerEvtStart(hsmn), 0x1U, kEvtInterfaceTagBit));
}

constexpr Hsmn EvtHsmn(uint16_t type) {
  return static_cast<Hsmn>(BIT_READ(type, kHsmnBitMask, kEvtIdLowBitSize));
}

constexpr bool IsEvtHsmnValid(uint16_t type) {
  return EvtHsmn(type) != kHsmnUndef;
}

constexpr bool IsTimerEvt(uint16_t type) {
  return (BIT_READ(type, 0x3U, kEvtPrivateTagBit) == 0x0U);
}

constexpr bool IsPrivateEvt(uint16_t type) {
  return (BIT_READ(type, 0x3U, kEvtPrivateTagBit) == 0x1U);
}

constexpr bool IsInterfaceEvt(uint16_t type) {
  return (BIT_READ(type, 0x1U, kEvtInterfaceTagBit) == 0x1U);
}

constexpr uint8_t EvtIdx(uint16_t type) {
  const uint8_t id_low =
      static_cast<uint8_t>(BIT_READ(type, kEvtIdLowBitMask, 0));
  if (IsTimerEvt(type)) {
    return id_low;
  }
  if (IsPrivateEvt(type)) {
    return static_cast<uint8_t>(BIT_CLR(id_low, 0x1U, kEvtPrivateTagBit));
  }
  if (IsInterfaceEvt(type)) {
    return static_cast<uint8_t>(BIT_CLR(id_low, 0x1U, kEvtInterfaceTagBit));
  }
  return 0;
}

using Sequence = uint16_t;

}  // namespace fw

#endif  // FW_DEF_H