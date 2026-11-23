/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "SimpleAct.h"

#include "simple_act_event_map.h"

SimpleAct::SimpleAct()
    : fw::Active("SimpleAct", app::kSimpleAct, app::kPrioSimpleAct, fw::MakeSpan(stack_),
                 fw::MakeSpan(queue_mem_)),
      model_(hsmn(), this),
      machine_(&model_),
      adapter_(&model_, &machine_, simple_act_evt::type_to_handler) {
  RegisterHsm(&adapter_, &model_);
}
