/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef SYSMGR_MODEL_H
#define SYSMGR_MODEL_H

#include "fw_model.h"

#include "fw_evt.h"
#include "fw_timer.h"

#include "SysMgrInterface.h"

#include <cstdint>

namespace fw {
class Active;
}

class SysMgrModel : public fw::Model {
 public:
  static constexpr uint32_t kIdleCntPollMs = 2000U;
  static constexpr uint32_t kIdleCntScale =
      kIdleCntPollMs / app::kSysMgrIdleCntInitMs;

  // Correlates SendCfm to the active StartReq, StopReq, or RestartReq.
  fw::Evt in_evt_;
  fw::Timer state_timer_;
  fw::Timer idle_cnt_timer_;
  uint32_t max_idle_cnt_{0};
  uint32_t cpu_util_percent_{0};

  SysMgrModel(fw::Hsmn hsmn, fw::Active* container);
};

#endif  // SYSMGR_MODEL_H
