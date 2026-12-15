#ifndef S5P_HOST_H
#define S5P_HOST_H

#include "s5p_abi.h"

#define S5P_CATALOG_COUNT 14u

typedef struct {
    char        name[S5P_NAME_MAX];
    uint16_t    flags;
    uint16_t    reserved;
    uint32_t    load_offset;  /* offset from arena base */
    uint32_t    total_bytes;  /* aligned payload + bss */
    s5p_hooks_t hooks;
} s5p_loaded_plugin_t;

/* Optional filesystem & cache callbacks injected by the platform (camera CFS or host test). */
typedef struct {
    /* Read entire file at DOS path (e.g. "B:\\S5PLUG\\GYROFLOW.S5P") into dst[0..cap-1].
     * Return S5P_OK on success, S5P_ERR_NO_FILE if absent, or negative error. */
    int  (*read_file)(const char *path, uint8_t *dst, uint32_t cap, uint32_t *out_len, void *ctx);
    /* Optional cache flush after relocating a plugin into the arena. */
    void (*cache_sync)(void *addr, uint32_t len, void *ctx);
    /* Optional custom init invoker (NULL => call Thumb-2 entry pointer directly on camera). */
    int  (*invoke_init)(const s5p_header_t *hdr, uint8_t *payload_base,
                        const s5p_host_api_t *api, s5p_hooks_t *out_hooks, void *ctx);
    void *ctx;
} s5p_platform_t;

typedef struct {
    uint8_t            *arena;
    uint32_t            arena_size;
    uint32_t            arena_vaddr_base; /* e.g. S5P_ARENA_BASE_ADDR (0x07EE9000) */
    uint32_t            arena_cursor;
    uint16_t            claimed_caps;
    uint8_t             plugin_count;
    uint8_t             active_drive;     /* 'B', 'A', or 0 if none */
    uint32_t            rejected_count;
    int                 last_error;
    s5p_host_api_t      api;
    s5p_loaded_plugin_t plugins[S5P_MAX_PLUGINS];
} s5p_host_t;

/* Canonical drop-in plugin filenames probed in B:\S5PLUG\ (fallback A:\S5PLUG\). */
extern const char *const s5p_catalog_filenames[S5P_CATALOG_COUNT];

uint32_t s5p_crc32(const uint8_t *data, uint32_t len);

void s5p_host_init(s5p_host_t *host,
                   uint8_t *arena,
                   uint32_t arena_size,
                   uint32_t arena_vaddr_base,
                   const s5p_host_api_t *api);

/* Validate, relocate, and register a single .S5P image already in memory. */
int s5p_host_load_image(s5p_host_t *host,
                        const uint8_t *file_buf,
                        uint32_t file_len,
                        const s5p_platform_t *plat);

/* Probe B:\S5PLUG\<file> (fallback A:\S5PLUG\<file>) for every canonical plugin.
 * File present => loaded; file absent => skipped silently.
 * Returns number of loaded plugins (>= 0). */
int s5p_host_probe_sd(s5p_host_t *host,
                      uint8_t *scratch_buf,
                      uint32_t scratch_cap,
                      const s5p_platform_t *plat);

/* Shared event-bus dispatchers (safe no-ops when 0 plugins loaded). */
void s5p_dispatch_standby_tick(const s5p_host_t *host, const s5p_clip_info_t *info);
void s5p_dispatch_rec_start(const s5p_host_t *host, const s5p_clip_info_t *info);
void s5p_dispatch_rec_frame(const s5p_host_t *host, uint32_t frame_idx);
void s5p_dispatch_rec_stop(const s5p_host_t *host, const s5p_clip_info_t *info);
void s5p_dispatch_osd_paint(const s5p_host_t *host, const s5p_osd_t *osd, const s5p_clip_info_t *info);
void s5p_dispatch_chord(const s5p_host_t *host, uint32_t btn_mask, const s5p_clip_info_t *info);

/* Shared zero-malloc KEY=INT config parser for per-plugin .TXT files on Slot 2.
 * Returns 0 on match, -1 if key not found or value malformed. */
int s5p_parse_cfg_int(const char *text, uint32_t text_len, const char *key, int32_t *out_val);

#endif
