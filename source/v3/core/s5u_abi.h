#ifndef S5U_ABI_H
#define S5U_ABI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef S5U_CAMERA
#define S5U_CODE  __attribute__((section("__S5U,__text,regular,pure_instructions")))
#define S5U_CONST __attribute__((section("__S5U,__const")))
#else
#define S5U_CODE
#define S5U_CONST
#endif

/* Volatile postboot4 RAM envelope (128 KiB: 0x07EE7000..0x07F06FFF).
 * Zero postboot4 flash writes — loaded from B:\S5U.BIN or A:\S5U.BIN by postboot2 loader.
 *
 * Layout:
 *   0x07EE7000..0x07EE8FFF (  8 KiB): S5U.BIN resident plugin host (entry @ 0x07EE7021)
 *   0x07EE9000..0x07F05FFF (116 KiB): .S5P relocatable plugin arena
 *   0x07F06000..0x07F06FFF (  4 KiB): Mutable host state + mailbox + startup stack
 */
#define S5U_PARTITION_CACHED   0x07EE7000u
#define S5U_STAGE_CACHED       0x07EE7020u
#define S5U_ENTRY_ADDR         0x07EE7021u
#define S5U_CORE_LIMIT         0x07EE9000u /* 8 KiB strict ceiling below plugin arena */
#define S5U_MUTABLE_CACHED     0x07F06000u
#define S5U_MUTABLE_UNCACHED   0x87F06000u
#define S5U_MUTABLE_SIZE       0x1000u     /* 4 KiB */

/* Mutable region subranges inside 0x07F06000..0x07F06FFF */
#define S5U_OFF_MAILBOX        0x0000u /*  256 B: 0x07F06000..0x07F060FF */
#define S5U_OFF_PLUGIN_HOST    0x0100u /*  768 B: 0x07F06100..0x07F063FF (sizeof(s5p_host_t) ~ 492 B on ARM32) */
#define S5U_OFF_CFG_SCRATCH    0x0400u /*  512 B: 0x07F06400..0x07F065FF (off-stack path + .TXT read buffer) */
#define S5U_OFF_STACK          0x0600u /* 2560 B: 0x07F06600..0x07F06FFF (2556 B above S5ST canary) */
#define S5U_STACK_BYTES        0x0A00u /* 2560 B */
#define S5U_STACK_CANARY       0x53355354u /* "S5ST" */

#define S5U_BIN_MAGIC          0x31553553u /* "S5U1" */
#define S5U_SCHEMA_ID          0x00030002u /* v3.0 zero-menu .S5P plugin host */
#define S5U_SCHEMA_ID_V11      0x00030011u /* v3.1 Stage-2 API v1.1 plugin host */

/* Optional Stage-1/Stage-2 chainload layout (zero reflash on v2.4 postboot2):
 *   0x07EE7000..0x07EE7FFF ( 4 KiB): Stage-1 S5U.BIN (entry 0x07EE7021, <= 4064 B)
 *   0x07EE8000..0x07EEDBFF (23 KiB): Stage-2 S5PLUG\S5UCORE.BIN (64 B hdr + payload @ 0x07EE8040)
 *   0x07EEDC00..0x07EEDFFF ( 1 KiB): Reserved 4-slot CineLook bank (Slots 0..3)
 *   0x07EEE000..0x07EFDFFF (64 KiB): Relocatable .S5P plugin arena (Stage-2 mode)
 */
#define S5U_STAGE1_LIMIT       0x07EE8000u
#define S5U_STAGE2_FILE_CACHED 0x07EE8000u
#define S5U_STAGE2_BASE_CACHED 0x07EE8040u
#define S5U_STAGE2_ENTRY_ADDR  0x07EE8041u
#define S5U_STAGE2_LIMIT       0x07EEDC00u
#define S5U_STAGE2_MAX_FILE    (S5U_STAGE2_LIMIT - S5U_STAGE2_FILE_CACHED) /* 23 KiB */
#define S5U_STAGE2_MAX_PAYLOAD (S5U_STAGE2_LIMIT - S5U_STAGE2_BASE_CACHED) /* 23,488 B */
#define S5U_STAGE2_ARENA_BASE  0x07EEE000u
#define S5U_STAGE2_ARENA_SIZE  (S5U_WORKER_STACK_ADDR - S5U_STAGE2_ARENA_BASE) /* 64 KiB */

/* Top 24 KiB of the 116 KiB arena used as temporary file-read scratch during boot probe.
 * Next 8 KiB below scratch (0x07EFE000..0x07EFFFFF) is the dedicated 8-byte-aligned stack
 * for the low-priority (pri=222) 50 Hz background runtime worker task (sized >= 8 KiB
 * for Panasonic CFS sd_open/sd_write/sd_close + IRQ stack headroom).
 * Plugins load from the bottom of the arena upward (84 KiB usable: 0x07EE9000..0x07EFDFFF). */
#define S5U_SD_SCRATCH_ADDR    0x07F00000u
#define S5U_SD_SCRATCH_CAP     0x6000u /* 24 KiB */
#define S5U_WORKER_STACK_SIZE  0x2000u /*  8 KiB */
#define S5U_WORKER_STACK_ADDR  (S5U_SD_SCRATCH_ADDR - S5U_WORKER_STACK_SIZE) /* 0x07EFE000 */
#define S5U_USABLE_ARENA_SIZE  (S5U_WORKER_STACK_ADDR - 0x07EE9000u)         /* 84 KiB */

#endif
