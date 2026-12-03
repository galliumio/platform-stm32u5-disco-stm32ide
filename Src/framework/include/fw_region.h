/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Statechart on an Active thread (adapter/model pointers; no queue).
 ******************************************************************************/

#ifndef FW_REGION_H
#define FW_REGION_H

#include "fw_def.h"

namespace fw {

class Active;
class Evt;
class IScxmlAdapter;
class Model;

// Pointer shell for one chart (main lives as Active::m_main_reg_).
class Region {
 public:
  Region() = default;
  Region(Region const&) = delete;
  Region& operator=(Region const&) = delete;

  /**
   * @brief Binds the scxmlcc adapter and model for this region.
   * @param adapter scxmlcc bridge for the statechart.
   * @param model model for the statechart.
   */
  void Attach(IScxmlAdapter* adapter, Model* model);

  /**
   * @brief Registers with model's container Active and initializes the statechart.
   * @note Call on that active thread after Start(). Model must already reference the container.
   */
  void Init();

  void Dispatch(Evt* evt);

  Active* container() const;
  IScxmlAdapter* adapter() const { return adapter_; }
  Model* model() const { return model_; }
  bool initialized() const { return initialized_; }

 private:
  friend class Active;

  // Initializes the statechart after registration (initial transitions and internal events).
  void InitHsm();

  IScxmlAdapter* adapter_{nullptr};
  Model* model_{nullptr};
  bool initialized_{false};
};

}  // namespace fw

#endif  // FW_REGION_H