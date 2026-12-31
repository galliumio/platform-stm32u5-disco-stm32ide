/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef SIMPLE_ACT_MODEL_H
#define SIMPLE_ACT_MODEL_H

#include "fw_model.h"

#include "fw_evt.h"
#include "fw_timer.h"

namespace fw {
class Active;
}

class SimpleActModel : public fw::Model {
 public:
  // Correlates SendCfm to the active StartReq or StopReq.
  fw::Evt in_evt_;
  fw::Timer test_timer_;

  SimpleActModel(fw::Hsmn hsmn, fw::Active* container);
};

#endif  // SIMPLE_ACT_MODEL_H
