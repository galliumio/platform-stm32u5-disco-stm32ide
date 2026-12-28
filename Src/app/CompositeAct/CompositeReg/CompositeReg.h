/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_COMPOSITE_REG_H
#define APP_COMPOSITE_REG_H

#include "fw_region.h"
#include "fw_evt.h"
#include "fw_scxml_adapter.h"

#include "fw_def.h"
#include "app_hsmn.h"
#include "CompositeRegModel.h"
#include "composite_reg.h"

#include <cstdint>

#undef ADD_EVT
#define ADD_EVT(e_) e_,

#define COMPOSITE_REG_TIMER_EVT \
  ADD_EVT(TestTimer)

#define COMPOSITE_REG_PRIVATE_EVT \
  ADD_EVT(Done) \
  ADD_EVT(Failed)

class CompositeReg : public fw::Region {
 public:
  // Test timer period (milliseconds).
  static constexpr uint32_t kTestTimerMs = 200U;

  // Timer and private evt ids for this chart.
  class evt {
   public:
    enum : uint16_t {
      kTimerEvtStart = fw::TimerEvtStart(app::kCompositeReg),
      COMPOSITE_REG_TIMER_EVT
    };

    enum : uint16_t {
      kPrivateEvtStart = fw::PrivateEvtStart(app::kCompositeReg),
      COMPOSITE_REG_PRIVATE_EVT
    };
  };

  /**
   * @brief Owns the region triplet and attaches it for later Init().
   * @param container Queue-owning Active (CompositeAct).
   * @param index Region slot (0 .. app::kCompositeRegCount - 1). Hsmn is app::kCompositeReg + index.
   */
  CompositeReg(fw::Active* container, uint16_t index);

  uint16_t index() const { return index_; }

  // Timer and private evt classes for this chart.
  class Failed : public fw::ErrorEvt {
   public:
    Failed(fw::Error error, fw::Hsmn origin = fw::kHsmnUndef, fw::Reason reason = 0)
        : ErrorEvt(evt::Failed, error, origin, reason) {}
  };

 private:
  uint16_t index_{0};
  CompositeRegModel model_;
  sc_composite_reg machine_;
  fw::ScxmlAdapter<sc_composite_reg> adapter_;
};

#endif  // APP_COMPOSITE_REG_H
