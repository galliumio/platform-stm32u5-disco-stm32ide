/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_SCXML_ADAPTER_H
#define FW_SCXML_ADAPTER_H

#include "fw_assert.h"
#include "fw_evt.h"
#include "fw_model.h"

#include <cstdint>
#include <cstdio>

namespace fw {

// scxmlcc bridge: dispatch_int per evt accepted into the statechart.
class IScxmlAdapter {
 public:
  virtual ~IScxmlAdapter() = default;

  // Runs statechart initial transitions once.
  virtual void Init() = 0;

  /**
   * @brief Runs dispatch_int for one statechart dispatch step.
   * @param evt Event for this step; sets model curr_evt during dispatch_int.
   */
  virtual void DispatchMicroStep(Evt* evt) = 0;
};

// Binds a generated sc_* machine to a statechart user_model.
template <class Machine>
class ScxmlAdapter : public IScxmlAdapter {
 public:
  using UserModel = typename Machine::user_model;
  using MachineEvent = typename Machine::event;

  /**
   * @brief Stores statechart Model, machine, and type_to_handler callback.
   * @param model Statechart Model with in_evt and timers.
   * @param machine scxmlcc machine instance.
   * @param type_to_handler Maps packed evt type to statechart event token.
   */
  ScxmlAdapter(UserModel* model, Machine* machine,
               MachineEvent (*type_to_handler)(uint16_t type))
      : model_(model), machine_(machine), type_to_handler_(type_to_handler) {
    FW_ASSERT(model != nullptr && machine != nullptr && type_to_handler != nullptr);
  }

  void Init() override {
    FW_ASSERT(machine_ != nullptr);
    machine_->init();
  }

  void DispatchMicroStep(Evt* evt) override {
    FW_ASSERT(machine_ != nullptr && type_to_handler_ != nullptr && model_ != nullptr &&
              evt != nullptr);

    MachineEvent machine_event = type_to_handler_(evt->type());
    if (machine_event == nullptr) {
      std::printf("fw::ScxmlAdapter: unmapped evt type 0x%x to %u\n",
                  static_cast<unsigned>(evt->type()), static_cast<unsigned>(evt->to()));
      return;
    }

    model_->set_curr_evt(evt);
    machine_->dispatch_int(machine_event);
    model_->set_curr_evt(nullptr);
  }

 private:
  UserModel* model_{nullptr};
  Machine* machine_{nullptr};
  // Maps packed evt type to statechart event token.
  MachineEvent (*type_to_handler_)(uint16_t){nullptr};
};

}  // namespace fw

#endif  // FW_SCXML_ADAPTER_H