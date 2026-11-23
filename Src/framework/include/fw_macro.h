/*******************************************************************************
 * Copyright (c) 2026 Lawrence Lo. MIT License — see repository LICENSE.
 ******************************************************************************/

#ifndef FW_MACRO_H
#define FW_MACRO_H

#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
#include "fw_os_port.h"

// Opens a nested critical section and saves interrupt posture.
#define FW_CRIT_ENTRY() \
    fw::os::CritStat crit_; \
    fw::os::CritEntry(&crit_)

// Closes the critical section opened by FW_CRIT_ENTRY.
#define FW_CRIT_EXIT() fw::os::CritExit(crit_)
#endif

#define STRING_COPY(to_, from_, len_) \
    do { \
        strncpy((to_), (from_), (len_)); \
        if ((len_) > 0) { \
            (to_)[(len_) - 1] = '\0'; \
        } \
    } while(0)

#define STRBUF_COPY(to_, from_)     STRING_COPY(to_, from_, sizeof(to_))
#define STRING_EQUAL(s1_, s2_) (strcmp((s1_), (s2_)) == 0)
#define STRBUF_EQUAL(b_, s_) (strncmp((b_), (s_), sizeof(b_)) == 0)
#define STRING_TO_NUM(s, base) (strtoul(s, NULL, base))

#define CONST_STRING_LEN(a_)        (sizeof(a_) - 1)

#define ARRAY_COUNT(a_)             (sizeof(a_) / sizeof((a_)[0]))

#define LESS(a_, b_)                (((a_) < (b_)) ? (a_) : (b_))
#define GREATER(a_, b_)             (((a_) > (b_)) ? (a_) : (b_))

#define ROUND_UP_MASK(a_, m_)       (((a_) + (m_)) & ~(m_))
#define ROUND_UP_4(a_)              ROUND_UP_MASK((a_), 0x3)
#define ROUND_UP_8(a_)              ROUND_UP_MASK((a_), 0x7)
#define ROUND_UP_16(a_)             ROUND_UP_MASK((a_), 0xF)
#define ROUND_UP_32(a_)             ROUND_UP_MASK((a_), 0x1F)

#define ROUND_DOWN_MASK(a_, m_)     ((a_) & ~(m_))
#define ROUND_DOWN_4(a_)            ROUND_DOWN_MASK((a_), 0x3)
#define ROUND_DOWN_8(a_)            ROUND_DOWN_MASK((a_), 0x7)
#define ROUND_DOWN_16(a_)           ROUND_DOWN_MASK((a_), 0xF)
#define ROUND_DOWN_32(a_)           ROUND_DOWN_MASK((a_), 0x1F)

#define ROUND_UP_DIV(a_, d_)        (((a_) + (d_) - 1) / (d_))
#define ROUND_UP_DIV_4(a_)          ROUND_UP_DIV((a_), 4)
#define ROUND_UP_DIV_8(a_)          ROUND_UP_DIV((a_), 8)

#define IS_ALIGNED_MASK(a_, m_)     (((uint32_t)(a_) & (m_)) == 0)
#define IS_ALIGNED_4(a_)            IS_ALIGNED_MASK((a_), 0x3)
#define IS_ALIGNED_8(a_)            IS_ALIGNED_MASK((a_), 0x7)

#define BYTE_TO_SHORT(a1_, a0_)     (((((uint16_t)(a1_)) & 0xFF) << 8) | (((uint16_t)(a0_)) & 0xFF))
#define BYTE_TO_LONG(a3_, a2_, a1_, a0_) \
  ((((((uint32_t)(a3_)) & 0xFF) << 24) | ((((uint32_t)(a2_)) & 0xFF) << 16)) | \
   ((((uint32_t)(a1_)) & 0xFF) << 8) | (((uint32_t)(a0_)) & 0xFF))
#define BYTE_0(a_)                  ((a_) & 0xFF)
#define BYTE_1(a_)                  (((a_) >> 8) & 0xFF)
#define BYTE_2(a_)                  (((a_) >> 16) & 0xFF)
#define BYTE_3(a_)                  (((a_) >> 24) & 0xFF)

#define BIT_MASK_AT(b_)             (1UL << (b_))
#define BIT_MASK_UP_TO(b_)          (BIT_MASK_AT(b_) | (BIT_MASK_AT(b_) - 1))
#define BIT_MASK_OF_RANGE(b1_, b0_) \
  ((BIT_MASK_UP_TO(b1_) & ~BIT_MASK_UP_TO(b0_)) | BIT_MASK_AT(b0_))
#define BIT_MASK_OF_SIZE(s_)        BIT_MASK_UP_TO((s_) - 1)

#define BIT_SET(a_, m_, b_)         ((a_) | ((m_) << (b_)))
#define BIT_CLR(a_, m_, b_)         ((a_) & ~((m_) << (b_)))
#define BIT_DEF(a_, m_, b_)         (((a_) & (m_)) << (b_))
#define BIT_READ(a_, m_, b_)        (((a_) >> (b_)) & (m_))
#define BIT_WRITE(a_, m_, b_, v_)   (BIT_CLR((a_), (m_), (b_)) | BIT_DEF((v_), (m_), (b_)))

#endif  // FW_MACRO_H