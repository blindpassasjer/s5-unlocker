// The host serializes colour initialization and owns the exclusive bank.
// Keep staged data disabled. The first reserved byte is private to the
// core and is cleared at boot and on both exits from initialization.
static S5U_CODE int set_look(const s5p_cinelook_t *cfg, int staging)
{
    if (cfg == NULL) {
        for (unsigned s = 0; s < S5U_V12_CINELOOK_SLOTS; ++s) {
            volatile s5p_cinelook_t *slot = S5U_V12_CINELOOK_SLOT(s);
            slot->pad_16axis[0] = 0;
            if (!staging) slot->enable = 0;
        }
        if (!staging) commit_looks();
        return 0;
    }
    unsigned slot = cfg->slot_idx;
    if (slot >= S5U_V12_CINELOOK_SLOTS) return S5P_ERR_BAD_SIZE;
    volatile s5p_cinelook_t *cl = S5U_V12_CINELOOK_SLOT(slot);
    if (staging && cl->enable) return S5P_ERR_CONFLICT;
    if (!cfg->enable) {
        cl->pad_16axis[0] = 0;
        if (!staging) {
            cl->enable = 0;
            commit_looks();
        }
        return 0;
    }
    int rc = prepare_look_stages(cfg->nr_off);
    if (rc) return rc;
    cl->enable = 0u;
    __asm__ volatile ("" ::: "memory");
    cl->target_style   = cfg->target_style;
    cl->apply_curve    = cfg->apply_curve;
    cl->apply_chroma   = cfg->apply_chroma;
    cl->mon_lut        = cfg->mon_lut;
    cl->apply_sat_luma = cfg->apply_sat_luma;
    cl->slot_idx       = (uint8_t)slot;
    cl->nr_off         = cfg->nr_off;
    cl->sat_vs_luma[0] = cfg->sat_vs_luma[0];
    cl->sat_vs_luma[1] = cfg->sat_vs_luma[1];
    for (uint32_t i = 0u; i < 4u; ++i) {
        cl->chroma_mat[i] = cfg->chroma_mat[i];
        cl->chroma_sat[i] = cfg->chroma_sat[i];
    }
    for (uint32_t i = 0u; i < 30u; ++i) {
        cl->curve_words[i] = cfg->curve_words[i];
    }
    cl->apply_16axis = cfg->apply_16axis;
    cl->apply_luma16 = cfg->apply_luma16;
    for (uint32_t i = 0u; i < 16u; ++i) {
        cl->sat16[i]     = cfg->sat16[i];
        cl->hue16[i]     = cfg->hue16[i];
        cl->luma16_lo[i] = cfg->luma16_lo[i];
        cl->luma16_hi[i] = cfg->luma16_hi[i];
    }
    __asm__ volatile ("" ::: "memory");
    if (staging) {
        cl->pad_16axis[0] = 1;
    } else {
        cl->enable = 1;
        commit_looks();
    }
    return 0;
}

static S5U_CODE int cam_api_set_cinelook(const s5p_cinelook_t *cfg)
{
    return set_look(cfg, 0);
}

S5U_CODE int s5u_stage_look(const s5p_cinelook_t *cfg)
{
    return set_look(cfg, 1);
}

S5U_CODE void s5u_finish_looks(int success)
{
    int changed = 0;
    for (unsigned s = 0; s < S5U_V12_CINELOOK_SLOTS; ++s) {
        volatile s5p_cinelook_t *slot = S5U_V12_CINELOOK_SLOT(s);
        if (!slot->pad_16axis[0]) continue;
        slot->pad_16axis[0] = 0;
        if (success) {
            slot->enable = 1;
            changed = 1;
        }
    }
    if (changed) commit_looks();
}
