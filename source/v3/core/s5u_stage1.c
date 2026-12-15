/* S5U Stage-1 Chainloader (S5U.BIN @ 0x07EE7020, < 2 KiB).
 *
 * Fits easily inside v2.4 postboot2's 8,160 B S5U.BIN limit (zero camera reflash).
 * Uses the exact live-verified FW 2.9 CFS & cache entry points from s5u_entry.c:
 * reads B:\S5PLUG\S5UCORE.BIN (or A:\S5PLUG\S5UCORE.BIN) into uncached scratch
 * (0x87F00000), verifies S5U1 header + target + entry + IEEE CRC-32, copies payload
 * to cached 0x07EE8040, cleans D-cache + invalidates I-cache, and jumps to 0x07EE8041.
 */
#include <stddef.h>
#include <stdint.h>
#include "s5u_abi.h"

typedef uint32_t (*fn_parse_path_t)(const char *path, uint32_t *out_mount, const char **out_rel, uint16_t *opt);
typedef uint32_t (*fn_sd_open_t)(uint32_t mount, uint32_t *out_fd, const char *rel, uint32_t mode, uint32_t flags, uint32_t opt);
typedef uint32_t (*fn_sd_read_t)(uint32_t fd, void *dst, uint32_t len, uint32_t *io_count, uint32_t a4, const uint8_t *a5);
typedef uint32_t (*fn_sd_size_t)(uint32_t fd, uint64_t *out_size);
typedef uint32_t (*fn_sd_close_t)(uint32_t fd, uint32_t arg1);
typedef void     (*fn_void_t)(void);
typedef uint32_t (*fn_stage2_entry_t)(uint32_t loaded_slot);

/* Exact live-verified MC801 FW 2.9 addresses (identical to s5u_entry.c lines 408-433). */
#define FW29_PARSE_PATH   ((fn_parse_path_t)(uintptr_t)0x873113B5u)
#define FW29_SD_OPEN      ((fn_sd_open_t)(uintptr_t)0x865D36AFu)
#define FW29_SD_READ      ((fn_sd_read_t)(uintptr_t)0x865D376Du)
#define FW29_SD_SIZE      ((fn_sd_size_t)(uintptr_t)0x865D3D8Fu)
#define FW29_SD_CLOSE     ((fn_sd_close_t)(uintptr_t)0x865D3723u)
#define FW29_DCACHE_CLEAN ((fn_void_t)(uintptr_t)0x0640FF77u)
#define FW29_ICACHE_INVAL ((fn_void_t)(uintptr_t)0x06410027u)

#define S5U_TARGET_MC801_FW29 0x8012u
#define S5U_HDR_SIZE          64u

static S5U_CODE uint32_t s1_crc32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0u; i < len; ++i) {
        crc ^= (uint32_t)data[i];
        for (uint32_t b = 0u; b < 8u; ++b) {
            uint32_t mask = -(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static S5U_CODE uint32_t s1_read_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static S5U_CODE uint16_t s1_read_u16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static S5U_CODE int s1_try_load(const char *path, uint8_t *dst_nc, uint32_t cap, uint32_t *out_len)
{
    uint32_t mount = 0u;
    const char *rel = NULL;
    if (FW29_PARSE_PATH(path, &mount, &rel, NULL) != 0u || mount == 0u)
        return -1;

    uint32_t fd = 0u;
    if (FW29_SD_OPEN(mount, &fd, rel, 0u, 2u, 0u) != 0u)
        return -2;

    uint64_t fsz = 0u;
    if (FW29_SD_SIZE(fd, &fsz) != 0u || fsz < (uint64_t)(S5U_HDR_SIZE + 64u) || fsz > (uint64_t)cap) {
        (void)FW29_SD_CLOSE(fd, 0u);
        return -3;
    }

    uint32_t want = (uint32_t)fsz;
    uint32_t got = want;
    uint32_t status = FW29_SD_READ(fd, dst_nc, want, &got, 0u, NULL);
    (void)FW29_SD_CLOSE(fd, 0u);
    if (status != 0u || got != want)
        return -4;

    *out_len = got;
    return 0;
}

S5U_CODE uint32_t s5u_entry(uint32_t loaded_slot)
{
    uint8_t *src_nc = (uint8_t *)(uintptr_t)(S5U_SD_SCRATCH_ADDR | 0x80000000u);
    uint32_t flen = 0u;

    int rc = s1_try_load(
        (loaded_slot == 1u) ? "A:\\S5PLUG\\S5UCORE.BIN" : "B:\\S5PLUG\\S5UCORE.BIN",
        src_nc, S5U_STAGE2_MAX_FILE, &flen);
    if (rc != 0) {
        rc = s1_try_load(
            (loaded_slot == 1u) ? "B:\\S5PLUG\\S5UCORE.BIN" : "A:\\S5PLUG\\S5UCORE.BIN",
            src_nc, S5U_STAGE2_MAX_FILE, &flen);
    }

    volatile uint32_t *mbox = (volatile uint32_t *)(uintptr_t)(S5U_MUTABLE_UNCACHED + 0xD0u);
    if (rc != 0) {
        mbox[0] = S5U_BIN_MAGIC;
        mbox[1] = S5U_SCHEMA_ID_V11;
        mbox[8] = (uint32_t)(0xE5100000u | (uint32_t)(-rc));
        return 1u;
    }

    uint32_t magic  = s1_read_u32(src_nc + 0x00u);
    uint16_t abi    = s1_read_u16(src_nc + 0x04u);
    uint16_t target = s1_read_u16(src_nc + 0x06u);
    uint32_t plen   = s1_read_u32(src_nc + 0x08u);
    uint32_t entry  = s1_read_u32(src_nc + 0x0Cu);
    uint32_t crc    = s1_read_u32(src_nc + 0x14u);

    if (magic != S5U_BIN_MAGIC || abi != 1u || target != S5U_TARGET_MC801_FW29 ||
        entry != S5U_STAGE2_ENTRY_ADDR || plen < 64u || plen > S5U_STAGE2_MAX_PAYLOAD ||
        (plen & 1u) != 0u || flen != S5U_HDR_SIZE + plen) {
        mbox[0] = S5U_BIN_MAGIC;
        mbox[1] = S5U_SCHEMA_ID_V11;
        mbox[8] = 0xE5100010u;
        return 2u;
    }

    if (s1_crc32(src_nc + S5U_HDR_SIZE, plen) != crc) {
        mbox[0] = S5U_BIN_MAGIC;
        mbox[1] = S5U_SCHEMA_ID_V11;
        mbox[8] = 0xE5100011u;
        return 3u;
    }

    /* Copy verified payload into cached Stage-2 execution address (0x07EE8040),
     * then clean D-cache and invalidate I-cache for 100% cache coherency. */
    uint8_t *dst_c = (uint8_t *)(uintptr_t)S5U_STAGE2_BASE_CACHED;
    const uint8_t *pay = src_nc + S5U_HDR_SIZE;
    for (uint32_t i = 0u; i < plen; ++i) {
        dst_c[i] = pay[i];
    }

    FW29_DCACHE_CLEAN();
    FW29_ICACHE_INVAL();
    return ((fn_stage2_entry_t)(uintptr_t)S5U_STAGE2_ENTRY_ADDR)(loaded_slot);
}
