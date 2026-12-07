/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef COMPOSITE_REG_MODEL_H
#define COMPOSITE_REG_MODEL_H

#include "fw_model.h"

namespace fw {
class Active;
}

class CompositeRegModel : public fw::Model {
 public:
  CompositeRegModel(fw::Hsmn hsmn, fw::Active* container);
};

#endif  // COMPOSITE_REG_MODEL_H
