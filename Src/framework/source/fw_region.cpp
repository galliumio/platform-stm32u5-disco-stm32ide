/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#include "fw_region.h"

#include "fw_active.h"
#include "fw_assert.h"
#include "fw_evt.h"
#include "fw_model.h"
#include "fw_scxml_adapter.h"

namespace fw {

Active* Region::container() const {
  return model_ != nullptr ? model_->container() : nullptr;
}

void Region::Attach(IScxmlAdapter* adapter, Model* model) {
  FW_ASSERT(adapter != nullptr && model != nullptr);
  FW_ASSERT(!initialized_);
  FW_ASSERT(adapter_ == nullptr && model_ == nullptr);
  adapter_ = adapter;
  model_ = model;
}

void Region::Init() {
  FW_ASSERT(!initialized_);
  FW_ASSERT(model_ != nullptr);
  Active* const container = model_->container();
  FW_ASSERT(container != nullptr);
  container->Add(this);
}

void Region::InitHsm() {
  FW_ASSERT(adapter_ != nullptr && model_ != nullptr);
  FW_ASSERT(!initialized_);
  adapter_->Init();
  model_->DispatchInternals(*adapter_);
  initialized_ = true;
}

void Region::Dispatch(Evt* evt) {
  FW_ASSERT(evt != nullptr && adapter_ != nullptr && model_ != nullptr);
  FW_ASSERT(initialized_);
  if (!model_->AcceptTimerEvt(evt)) {
    return;
  }
  adapter_->DispatchMicroStep(evt);
  model_->DispatchInternals(*adapter_);
}

}  // namespace fw