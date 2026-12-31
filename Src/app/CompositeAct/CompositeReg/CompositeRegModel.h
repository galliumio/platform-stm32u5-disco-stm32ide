/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef COMPOSITE_REG_MODEL_H
#define COMPOSITE_REG_MODEL_H

#include "fw_model.h"

#include "fw_evt.h"
#include "fw_timer.h"

namespace fw {
class Active;
}

class CompositeRegModel : public fw::Model {
 public:
  // Correlates SendCfm to the active StartReq or StopReq.
  fw::Evt in_evt_;
  fw::Timer test_timer_;

  CompositeRegModel(fw::Hsmn hsmn, fw::Active* container);
};

#endif  // COMPOSITE_REG_MODEL_H
