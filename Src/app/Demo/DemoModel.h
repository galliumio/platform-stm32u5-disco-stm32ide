/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef DEMO_MODEL_H
#define DEMO_MODEL_H

#include "fw_model.h"

#include "fw_evt.h"
#include "fw_timer.h"

namespace fw {
class Active;
}

class DemoModel : public fw::Model {
 public:
  static constexpr uint32_t kPingPauseMs = 500U;

  fw::Timer ping_pause_timer_;
  fw::Hsmn peer_hsmn_;
  bool kickoff_ping_;

  DemoModel(fw::Hsmn hsmn, fw::Active* container, fw::Hsmn peer_hsmn, bool kickoff_ping);
};

#endif  // DEMO_MODEL_H
