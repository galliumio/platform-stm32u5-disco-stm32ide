/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "CompositeAct.h"

#include "composite_act_event_map.h"

CompositeAct::CompositeAct()
    : fw::Active("CompositeAct", app::kCompositeAct, app::kPrioCompositeAct, fw::MakeSpan(stack_),
                 fw::MakeSpan(queue_mem_)),
      model_(hsmn(), this),
      machine_(model_),
      adapter_(model_, machine_, composite_act_evt::type_to_handler) {
  RegisterHsm(&adapter_, &model_);
}