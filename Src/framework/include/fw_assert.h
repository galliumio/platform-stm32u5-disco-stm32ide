/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_ASSERT_H
#define FW_ASSERT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Portable assert hook invoked when FW_ASSERT fails.
 * @param file Compilation unit path from the compiler.
 * @param line Source line number.
 */
void fw_on_assert(char const* file, int line);

#ifdef __cplusplus
}
#endif

#define FW_ASSERT(cond) ((cond) ? (void)0 : fw_on_assert(__FILE__, __LINE__))

#endif  // FW_ASSERT_H