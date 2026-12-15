/* SYNCHRO.S5P — Live In-Camera 0.1 Hz Synchro Scan Plugin (S5 Unlocker API v1.1)
 *
 * Zero SD-card editing, works in M / C1 / C2 / C3:
 *   - In SEC/ISO or SEC/dB: 100% stock shutter behavior (Synchro Scan dormant,
 *     zero OSD drawn).
 *   - Switch SS/Gain Operation -> ANGLE/ISO (via Menu or Fn button):
 *     Your normal rear shutter wheel becomes a standby +/- 0.1 Hz Synchro Scan dial
 *     (while keeping normal ISO on screen), and a clean readout (e.g. "60.3Hz")
 *     appears in the top status bar. Automatically hides in Menus & Playback.
 *
 * Optional SD config: S5PLUG/SYNCHRO.TXT
 *   step_dhz=1   (step per wheel click in 0.1 Hz units; default 1 = 0.1 Hz)
 *   start_dhz=0  (0 = auto-seed from current shutter [default], else e.g. 600 = 60.0 Hz)
 *   osd_x=264    (top-bar X coordinate on 512x384 OSD; default 264)
 *   evf_x=370    (EVF only, 0..458; default 370)
 *   osd_y=7      (top-bar Y coordinate on 512x384 OSD; default 7)
 *
 * Private S5 FW 2.9 trial. One read-only UI state check shared with the host.
 */
#include "s5p_abi.h"

#define SYNCHRO_SS_GAIN_ANGLE_ISO 1u
#define SYNCHRO_MIN_DHZ           240u   /*   24.0 Hz */
#define SYNCHRO_MAX_DHZ           25000u /* 2500.0 Hz */

#define MAX_PILL_W 54u
#define PILL_H     11u
#define CLUT_TRANS 0u
#define CLUT_DARK  1u
#define CLUT_WHITE 2u

static const s5p_host_api_t *g_api;
static uint32_t g_step_dhz;
static uint32_t g_start_dhz;
static uint32_t g_target_dhz;
static uint32_t g_last_click_ms;
/* The host recentres dial input after applying a target. These are hundredths
 * of a degree, independent of the 0.1 Hz output step. The smallest standard
 * deflection in the inherited dial tests is 720. Verify smaller inputs on body. */
#define ANGLE_CENTER 18000u
#define ANGLE_NOISE 50u
static uint32_t g_rate_dhz, observed_rate, since, last_poll, neutral_since, pending_since;
static uint8_t g_have_click, tracking, neutral, armed, style, dial_mode, style2;
static int pending;
static uint16_t g_last_qid;
static uint16_t g_osd_x;
static uint16_t g_osd_y;
static uint16_t g_evf_x;
static struct { uint16_t x, width; } previous[2];
static uint8_t  g_active;





/* 5x7 bitmap font (MSB bit 4 = left pixel): 0-9, '.', 'H', 'z' (13 glyphs x 7 rows) */
static const uint8_t g_font5x7[13][7] = {
    { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, /* 0 */
    { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, /* 1 */
    { 0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F }, /* 2 */
    { 0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E }, /* 3 */
    { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, /* 4 */
    { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E }, /* 5 */
    { 0x0E, 0x10, 0x1E, 0x11, 0x11, 0x11, 0x0E }, /* 6 */
    { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, /* 7 */
    { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E }, /* 8 */
    { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C }, /* 9 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18 }, /* 10: '.' (2px left-aligned) */
    { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 }, /* 11: 'H' */
    { 0x00, 0x00, 0x1F, 0x02, 0x04, 0x08, 0x1F }, /* 12: 'z' */
};

/* Exact Q8.8 APEX Tv -> 0.1 Hz (2^(tv/256) * 10), division-free via 17-entry LUT */
static uint32_t seed_dhz_from_tv(uint16_t tv_q88) {
    static const uint16_t pow2_lut[17] = {
        1024u, 1069u, 1117u, 1166u, 1218u, 1272u, 1328u, 1387u,
        1448u, 1512u, 1579u, 1649u, 1722u, 1798u, 1878u, 1961u, 2048u
    };
    uint32_t whole = (uint32_t)(tv_q88 >> 8);
    if (whole < 4u) return SYNCHRO_MIN_DHZ;
    if (whole > 12u) return SYNCHRO_MAX_DHZ;
    uint32_t frac = (uint32_t)(tv_q88 & 0xFFu);
    uint32_t idx  = frac >> 4;
    uint32_t rem  = frac & 0xFu;
    uint32_t v    = (uint32_t)pow2_lut[idx] +
                    ((((uint32_t)pow2_lut[idx + 1u] - (uint32_t)pow2_lut[idx]) * rem) >> 4);
    uint32_t dhz  = (((v * 10u) << whole) + 512u) >> 10;
    if (dhz < SYNCHRO_MIN_DHZ) return SYNCHRO_MIN_DHZ;
    if (dhz > SYNCHRO_MAX_DHZ) return SYNCHRO_MAX_DHZ;
    return dhz;
}

/* Use the same snapshot for rate and quality. Fractional 47.952 fps
 * rounds to 95.9 Hz, while true 48.00 fps must give 96.0 Hz. */
static uint32_t rate_dhz(const s5p_clip_info_t *clip) {
    if (!clip || !clip->fps_den || !clip->fps_num) return 0;
    /* DC-S5 FW 2.9 Open Gate 2880x1920 uses a true 48 Hz timebase
     * (OG48_U32) even when its MQT row still reports 48000/1001.
     * Match only this quality and its flagged alias, never manual steps. */
    if ((clip->qid == 0x009Du || clip->qid == 0x809Du) &&
        clip->fps_num == 48000u && clip->fps_den == 1001u)
        return 960u;
    /* 180 deg = 2 * fps -> in 0.1 Hz units: 20 * fps_num / fps_den (division-free). */
    uint32_t num = clip->fps_num * 20u + (clip->fps_den >> 1);
    uint32_t dhz = 0u;
    uint32_t rem = 0u;
    for (int i = 31; i >= 0; --i) {
        rem = (rem << 1) | ((num >> (uint32_t)i) & 1u);
        if (rem >= clip->fps_den) {
            rem -= clip->fps_den;
            dhz |= (1u << (uint32_t)i);
        }
    }
    if (dhz >= SYNCHRO_MIN_DHZ && dhz <= SYNCHRO_MAX_DHZ) {
        return dhz;
    }
    return 0;
}

static void fill_rect(const s5p_osd_t *osd, uint16_t x0, uint16_t y0, uint16_t w, uint16_t h, uint8_t color) {
    for (uint16_t dy = 0u; dy < h; ++dy) {
        uint16_t y = (uint16_t)(y0 + dy);
        if (y >= osd->h) break;
        uint8_t *row = osd->fb + (uint32_t)y * (uint32_t)osd->pitch;
        for (uint16_t dx = 0u; dx < w; ++dx) {
            uint16_t x = (uint16_t)(x0 + dx);
            if (x >= osd->w) break;
            row[x] = color;
        }
    }
}

/* Render 5x7 glyph at crisp 1x scale (5x7 px) */
static void draw_glyph_1x(const s5p_osd_t *osd, uint16_t x0, uint16_t y0, uint8_t idx, uint8_t fg) {
    if (idx >= 13u) return;
    for (uint16_t r = 0u; r < 7u; ++r) {
        uint8_t bits = g_font5x7[idx][r];
        uint16_t py = (uint16_t)(y0 + r);
        if (py >= osd->h) break;
        uint8_t *row = osd->fb + (uint32_t)py * (uint32_t)osd->pitch;
        for (uint16_t c = 0u; c < 5u; ++c) {
            if ((bits & (uint8_t)(0x10u >> c)) != 0u) {
                uint16_t px = (uint16_t)(x0 + c);
                if (px < osd->w) {
                    row[px] = fg;
                }
            }
        }
    }
}

static void synchro_on_osd_paint(const s5p_osd_t *osd, const s5p_clip_info_t *info) {
    (void)info; /* Display only. All target changes belong to the worker. */
    if (osd == NULL || osd->fb == NULL || !osd->live_view_clean) {
        return;
    }

    unsigned page = !!(osd->reserved & S5P_OSD_SECOND);
    uint16_t x = (osd->reserved & S5P_OSD_EVF) ? g_evf_x : g_osd_x;
    uint16_t last = previous[page].width;
    if (last && (!g_active || previous[page].x != x)) {
        fill_rect(osd, previous[page].x, g_osd_y, last, PILL_H, CLUT_TRANS);
        previous[page].width = last = 0u;
    }
    if (!g_active) return;
    previous[page].x = x;

    /* Division-free decimal formatting of g_target_dhz -> e.g. "60.3Hz" or "120.5Hz" */
    static const uint16_t p10[5] = { 10000u, 1000u, 100u, 10u, 1u };
    uint32_t v = g_target_dhz;
    uint8_t glyphs[8];
    uint8_t n = 0u;
    uint8_t started = 0u;

    for (uint32_t i = 0u; i < 4u; ++i) {
        uint8_t d = 0u;
        while (v >= p10[i]) {
            v -= p10[i];
            d++;
        }
        if (d != 0u || started != 0u || i == 3u) {
            glyphs[n++] = d;
            started = 1u;
        }
    }
    glyphs[n++] = 10u; /* '.' */
    glyphs[n++] = (uint8_t)(v & 0xFu);
    glyphs[n++] = 11u; /* 'H' */
    glyphs[n++] = 12u; /* 'z' */

    /* Exact tight pill width around rendered glyphs (2px padding each side). */
    uint16_t text_w = 0u;
    for (uint8_t i = 0u; i < n; ++i) {
        text_w = (uint16_t)(text_w + ((glyphs[i] == 10u) ? 3u : 6u));
    }
    if (text_w > 0u) {
        text_w = (uint16_t)(text_w - 1u); /* trim trailing 1px kerning */
    }
    uint16_t pill_w = (uint16_t)(text_w + 4u);
    if (pill_w > MAX_PILL_W) {
        pill_w = MAX_PILL_W;
    }

    /* If pill shrank (e.g. 100.0Hz -> 99.9Hz), clear trailing strip cleanly. */
    if (last > pill_w) {
        fill_rect(osd, (uint16_t)(x + pill_w), g_osd_y,
                  (uint16_t)(last - pill_w), PILL_H, CLUT_TRANS);
    }
    previous[page].width = pill_w;

    /* Dark pill background (CLUT 1) + crisp white text (CLUT 2) */
    fill_rect(osd, x, g_osd_y, pill_w, PILL_H, CLUT_DARK);

    uint16_t cx = (uint16_t)(x + 2u);
    uint16_t cy = (uint16_t)(g_osd_y + 2u);
    for (uint8_t i = 0u; i < n && cx + 2u <= x + pill_w; ++i) {
        draw_glyph_1x(osd, cx, cy, glyphs[i], CLUT_WHITE);
        cx = (uint16_t)(cx + ((glyphs[i] == 10u) ? 3u : 6u));
    }
}

/* The v1.1 host suppresses paint callbacks in menus. Use the same
 * read-only UIST predicate as cam_v11_paint_osd_now on FW 2.9 only. */
#ifdef S5U_CAMERA
static int in_live_view(void) {
    return *(const volatile uint16_t *)(uintptr_t)0x08A9288Cu == 0x1001u;
}
#else
static int in_live_view(void);
#endif

static void lock_input(void) {
    tracking = neutral = armed = g_have_click = 0;
    pending = 0;
}

static void record_edge(const s5p_clip_info_t *info) {
    (void)info;
    lock_input();
}

static void synchro_on_standby_tick(const s5p_clip_info_t *live) {
    s5p_health_t h;
    s5p_exposure_t ex;
    if (!live || live->is_recording || !in_live_view() ||
        g_api->get_system_health(&h) || g_api->get_exposure_info(&ex)) {
        lock_input();
        return;
    }
    if (ex.ss_gain_mode != SYNCHRO_SS_GAIN_ANGLE_ISO) {
        lock_input();
        if (g_active && (ex.ss_gain_mode == 0 || ex.ss_gain_mode == 2) &&
            !g_api->set_shutter_synchro(0)) g_active = 0;
        return;
    }
    uint32_t rate = rate_dhz(live);
    if (live->qid != ex.qid || !ex.shutter_tv_q88 || ex.shutter_tv_q88 == 0x4000u ||
        !ex.shutter_angle_q88 || ex.shutter_angle_q88 > 36000u) {
        lock_input();
        return;
    }
    uint32_t now = h.tick_ms;
    uint8_t actual_style = g_api->get_photo_style ? g_api->get_photo_style() : live->photo_style;
    if (!tracking || now - last_poll > 250u || live->qid != g_last_qid ||
        rate != observed_rate || style != live->photo_style || actual_style != style2 ||
        dial_mode != ex.mode_dial) {
        lock_input();
        tracking = 1;
        since = now;
        observed_rate = rate;
        style = live->photo_style;
        style2 = actual_style;
        dial_mode = ex.mode_dial;
        g_last_qid = live->qid;
    }
    last_poll = now;
    /* First activation is immediate. Only a stable new rate resets a manual target.
     * Missing rate metadata and same-rate quality aliases preserve it. */
    if (!g_active || (rate && rate != g_rate_dhz && now - since >= 1000u)) {
        uint32_t seed = g_start_dhz ? g_start_dhz :
            (rate ? rate : seed_dhz_from_tv(ex.shutter_tv_q88));
        if (!g_api->set_shutter_synchro(seed)) {
            g_active = 1;
            g_target_dhz = seed;
            g_rate_dhz = rate;
        }
        neutral = armed = 0;
        pending = 0;
        return;
    }
    int direction = ex.shutter_angle_q88 > ANGLE_CENTER + ANGLE_NOISE ? 1 :
        (ex.shutter_angle_q88 < ANGLE_CENTER - ANGLE_NOISE ? -1 : 0);
    if (!armed) {
        if (direction) {
            /* Discard stale deflections and recenter without changing Hz. */
            neutral = 0;
            g_api->set_shutter_synchro(g_target_dhz);
            return;
        }
        if (!neutral) { neutral = 1; neutral_since = now; }
        if (now - since >= 1000u && now - neutral_since >= 100u) armed = 1;
        return;
    }
    if (!direction) { pending = 0; return; }
    /* Let recording/menu events cancel an apparent click before committing. */
    if (direction != pending) { pending = direction; pending_since = now; return; }
    if (now - pending_since < 32u) return;
    pending = 0;
    s5p_clip_info_t check;
    g_api->get_clip_info(&check);
    if (!in_live_view() || check.is_recording || check.qid != live->qid ||
        check.photo_style != style || rate_dhz(&check) != rate) {
        lock_input();
        return;
    }
    {
        uint32_t next, step = g_step_dhz;
        if (g_have_click) {
            uint32_t dt = now - g_last_click_ms;
            if (dt < 90u) step *= 10u;
            else if (dt < 180u) step *= 5u;
        }
        /* Rear wheel right increases angle (> 18000) -> higher Hz (+step);
         * rear wheel left decreases angle (< 18000) -> lower Hz (-step). */
        if (ex.shutter_angle_q88 > ANGLE_CENTER) {
            next = (g_target_dhz + step <= SYNCHRO_MAX_DHZ)
                ? (g_target_dhz + step) : SYNCHRO_MAX_DHZ;
        } else {
            next = (g_target_dhz >= SYNCHRO_MIN_DHZ + step)
                ? (g_target_dhz - step) : SYNCHRO_MIN_DHZ;
        }
        if (g_api->set_shutter_synchro(next) == 0) {
            g_target_dhz = next;
            g_last_click_ms = now;
            g_have_click = 1;

        }
    }
}

int s5p_plugin_init(const s5p_host_api_t *api, s5p_hooks_t *out_hooks) {
    if (api == NULL || out_hooks == NULL ||
        api->abi_ver != S5P_ABI_VER || api->camera_id != S5P_CAM_DC_S5_FW29 || api->api_minor < S5P_API_MINOR_V12) {
        return S5P_ERR_BAD_ABI;
    }
    if (!api->get_clip_info || !api->get_system_health || api->get_exposure_info == NULL || api->set_shutter_synchro == NULL) {
        return S5P_ERR_INIT_FAIL;
    }

    g_api = api;
    g_step_dhz = 1u;  /* 0.1 Hz per rear-wheel click */
    g_start_dhz = 0u; /* auto-seed from current shutter */
    g_target_dhz = 600u;
    g_last_click_ms = 0u;
    g_rate_dhz = 0u;
    lock_input();
    g_last_qid = 0u;
    g_osd_x = 264u;
    g_osd_y = 7u;
    g_evf_x = 370u;
    previous[0].width = previous[1].width = 0u;
    g_active = 0u;


    if (api->cfg_read_int != NULL) {
        int32_t v = 0;
        if (api->cfg_read_int("SYNCHRO.TXT", "step_dhz", &v) == 0 && v >= 1 && v <= 50) {
            g_step_dhz = (uint32_t)v;
        }
        if (api->cfg_read_int("SYNCHRO.TXT", "start_dhz", &v) == 0 &&
            v >= (int32_t)SYNCHRO_MIN_DHZ && v <= (int32_t)SYNCHRO_MAX_DHZ) {
            g_start_dhz = (uint32_t)v;
        }
        if (api->cfg_read_int("SYNCHRO.TXT", "osd_x", &v) == 0 && v >= 0 && v <= 416) {
            g_osd_x = (uint16_t)v;
        }
        if (api->cfg_read_int("SYNCHRO.TXT", "evf_x", &v) == 0 && v >= 0 && v <= 458)
            g_evf_x = (uint16_t)v;
        if (api->cfg_read_int("SYNCHRO.TXT", "osd_y", &v) == 0 && v >= 0 && v <= 366) {
            g_osd_y = (uint16_t)v;
        }
    }

    out_hooks->on_standby_tick = synchro_on_standby_tick;
    out_hooks->on_rec_start = record_edge;
    out_hooks->on_rec_stop = record_edge;
    out_hooks->on_rec_frame = NULL;
    out_hooks->on_osd_paint = synchro_on_osd_paint;
    return S5P_OK;
}
