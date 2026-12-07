/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "CompositeReg.h"

#include "app_hsmn.h"
#include "composite_reg_event_map.h"
#include "fw_assert.h"

CompositeReg::CompositeReg(fw::Active* container, uint16_t index)
    : index_(index),
      model_(static_cast<fw::Hsmn>(app::kCompositeReg + index), container),
      machine_(model_),
      adapter_(model_, machine_, composite_reg_evt::type_to_handler) {
  FW_ASSERT(container != nullptr);
  FW_ASSERT(index < app::kCompositeRegCount);
  Attach(&adapter_, &model_);
}