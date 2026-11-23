/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Temporary harness thread until console tests replace it.
 ******************************************************************************/

#ifndef TEST_THREAD_H
#define TEST_THREAD_H

/**
 * @brief Starts the harness worker thread.
 * @return False when ThreadStart fails.
 * @note Call after Fw::Init and before Fw::Start.
 */
bool TestThreadStart();

#endif  // TEST_THREAD_H
