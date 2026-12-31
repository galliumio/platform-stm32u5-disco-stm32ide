/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * App HSMN assignments and thread priorities.
 ******************************************************************************/

#ifndef APP_HSMN_H
#define APP_HSMN_H

#include "fw_def.h"
#include "fw_os_port.h"

namespace app {

// App HSMN (Hierarchical State Machine Number) definition.
// For HSM with multiple instances, this is the HSMN of the first instance.
#define APP_HSM \
  ADD_HSM(kDemo, 2) \
  ADD_HSM(kSimpleAct, 1) \
  ADD_HSM(kCompositeAct, 1) \
  ADD_HSM(kCompositeReg, 4) \
  ADD_HSM(kSysMgr, 1)

#define ALIAS_HSM \
  ADD_ALIAS(kDemo1, kDemo) \
  ADD_ALIAS(kDemo2, kDemo + 1)

#undef ADD_HSM
#undef ADD_ALIAS
#define ADD_HSM(hsmn_, count_) \
  hsmn_, hsmn_##Count = (count_), hsmn_##Last = (hsmn_) + (count_)-1,
#define ADD_ALIAS(alias_, to_) alias_ = (to_),

enum : fw::Hsmn {
  kHsmAppStart = fw::kHsmnUndef,
  APP_HSM
  kHsmCount,
  ALIAS_HSM
};

// Compile-time check that kHsmCount fits the Fw routing table.
static_assert(kHsmCount <= fw::kMaxHsmCount,
              "APP_HSM allocation exceeds Fw routing table (fw::kMaxHsmCount)");

// fw::os priorities (0 = highest, max 63).
// One kPrio* per resident Active thread (passed to fw::Active / ThreadStart).

enum : uint8_t {
  kPrioSysMgr = 37U,
  kPrioDemo1 = 38U,
  kPrioDemo2 = 39U,
  kPrioSimpleAct = 40U,
  // CompositeAct runs its main statechart and all four CompositeReg regions.
  kPrioCompositeAct = 41U,
  // Priority for the test_thread harness worker.
  kPrioTestThread = 42U,
};

}  // namespace app

#endif  // APP_HSMN_H