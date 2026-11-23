/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Common status codes for confirmation and response events.
 ******************************************************************************/

#ifndef FW_ERROR_H
#define FW_ERROR_H

#include <cstdint>

namespace fw {

// Standard result codes carried on ErrorEvt.
enum Error : uint8_t {
  kErrorSuccess = 0,
  kErrorUnspec,
  kErrorMsg,
  kErrorAborted,
  kErrorTimeout,
  kErrorHal,
  kErrorHardware,
  kErrorHsmn,
  kErrorState,
  kErrorUnavail,
  kErrorParam,
  kErrorNetwork,
  kErrorAuth,
};

// Optional detail word for failures on ErrorEvt.
using Reason = uint16_t;

}  // namespace fw

#endif  // FW_ERROR_H