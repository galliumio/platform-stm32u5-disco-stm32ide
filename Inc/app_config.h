/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 *
 * Selects which resident app launches. DemoPing, SimpleAct, and CompositeAct
 * share board LEDs (LED1 and LED2), so at most one may be enabled at a time.
 ******************************************************************************/

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#ifndef APP_ENABLE_DEMO_PING
#define APP_ENABLE_DEMO_PING 0
#endif

// CompositeAct is the default app when nothing else is selected.
#ifndef APP_ENABLE_COMPOSITE_ACT
#define APP_ENABLE_COMPOSITE_ACT (APP_ENABLE_DEMO_PING ? 0 : 1)
#endif
#ifndef APP_ENABLE_SIMPLE_ACT
#define APP_ENABLE_SIMPLE_ACT \
  ((APP_ENABLE_DEMO_PING || APP_ENABLE_COMPOSITE_ACT) ? 0 : 1)
#endif

#if (APP_ENABLE_DEMO_PING + APP_ENABLE_SIMPLE_ACT + APP_ENABLE_COMPOSITE_ACT) > 1
#error Enable only one of DEMO_PING, SIMPLE_ACT, COMPOSITE_ACT (shared board LEDs).
#endif

// The harness worker drives the enabled start/stop actor.
#ifndef APP_ENABLE_TEST_THREAD
#define APP_ENABLE_TEST_THREAD \
  ((APP_ENABLE_SIMPLE_ACT || APP_ENABLE_COMPOSITE_ACT) ? 1 : 0)
#endif

#endif  // APP_CONFIG_H
