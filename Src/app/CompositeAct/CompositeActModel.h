/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef COMPOSITE_ACT_MODEL_H
#define COMPOSITE_ACT_MODEL_H

#include "fw_model.h"

#include "app_hsmn.h"
#include "fw_evt.h"
#include "fw_timer.h"

#include "CompositeReg.h"

#include <array>
#include <cstddef>

namespace fw {
class Active;
}

class CompositeActModel : public fw::Model {
 public:
  static constexpr std::size_t kRegionCount = app::kCompositeRegCount;

  // Correlates SendCfm to the active StartReq or StopReq.
  fw::Evt in_evt_;
  fw::Timer state_timer_;
  // Contained regions. Slot i has hsmn app::kCompositeReg + i.
  std::array<CompositeReg, kRegionCount> regions_;

  CompositeActModel(fw::Hsmn hsmn, fw::Active* container);
};

#endif  // COMPOSITE_ACT_MODEL_H