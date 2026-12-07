/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef APP_COMPOSITE_REG_H
#define APP_COMPOSITE_REG_H

#include "fw_region.h"
#include "fw_scxml_adapter.h"

#include "fw_def.h"
#include "CompositeRegModel.h"
#include "composite_reg.h"

#include <cstdint>

class CompositeReg : public fw::Region {
 public:
  /**
   * @brief Owns the region triplet and attaches it for later Init().
   * @param container Queue-owning Active (CompositeAct).
   * @param index Region slot (0 .. app::kCompositeRegCount - 1). Hsmn is app::kCompositeReg + index.
   */
  CompositeReg(fw::Active* container, uint16_t index);

  uint16_t index() const { return index_; }

 private:
  uint16_t index_{0};
  CompositeRegModel model_;
  sc_composite_reg machine_;
  fw::ScxmlAdapter<sc_composite_reg> adapter_;
};

#endif  // APP_COMPOSITE_REG_H