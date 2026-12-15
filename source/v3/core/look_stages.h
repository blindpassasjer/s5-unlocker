static S5U_CODE int cam_v12_install_nr_hooks(int check_only)
{
    int rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_TDNR_HOOK_ADDR, FW29_NR_TDNR_HOOK_STOCK, FW29_NR_TDNR_HOOK_PATCH,
        FW29_NR_TDNR_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_tdnr_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_SHARP1_HOOK_ADDR, FW29_NR_SHARP1_HOOK_STOCK, FW29_NR_SHARP1_HOOK_PATCH,
        FW29_NR_SHARP1_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_sharp1_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_SHARP2_HOOK_ADDR, FW29_NR_SHARP2_HOOK_STOCK, FW29_NR_SHARP2_HOOK_PATCH,
        FW29_NR_SHARP2_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_sharp2_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_2D1_HOOK_ADDR, FW29_NR_2D1_HOOK_STOCK, FW29_NR_2D1_HOOK_PATCH,
        FW29_NR_2D1_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_2d1_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_2D2_HOOK_ADDR, FW29_NR_2D2_HOOK_STOCK, FW29_NR_2D2_HOOK_PATCH,
        FW29_NR_2D2_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_2d2_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_NR_2D3_HOOK_ADDR, FW29_NR_2D3_HOOK_STOCK, FW29_NR_2D3_HOOK_PATCH,
        FW29_NR_2D3_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_nr_2d3_hook_asm | 1u);
    if (rc != 0) return rc;
    return rc;
}

static S5U_CODE int cam_v12_install_cinelook_hooks(int check_only)
{
    int rc = cam_v12_install_one_hook(check_only,
        FW29_ISP_FRONT_HOOK_ADDR, FW29_ISP_FRONT_HOOK_STOCK, FW29_ISP_FRONT_HOOK_PATCH,
        FW29_ISP_FRONT_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_isp_front_hook_asm | 1u);
    if (rc != 0)
        return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_ISP_YC_HOOK_ADDR, FW29_ISP_YC_HOOK_STOCK, FW29_ISP_YC_HOOK_PATCH,
        FW29_ISP_YC_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_isp_yc_hook_asm | 1u);
    if (rc != 0)
        return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_YC_BUILD_HOOK_ADDR, FW29_YC_BUILD_HOOK_STOCK, FW29_YC_BUILD_HOOK_PATCH,
        FW29_YC_BUILD_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_yc_build_hook_asm | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_ISP_BACK_16AXIS_HOOK_ADDR, FW29_ISP_BACK_16AXIS_HOOK_STOCK,
        FW29_ISP_BACK_16AXIS_HOOK_PATCH, FW29_ISP_BACK_16AXIS_CAVE_ADDR,
        (uint32_t)(uintptr_t)&cam_v12_isp_back_16axis_hook | 1u);
    if (rc != 0) return rc;
    /* Allow Panasonic's View Assist applier (0x066AE6EC) + Fn button (0xB2 @ 0x066BA2F2)
     * + LCD View Assist hook (0x066AE754) on CINELOOK target_style so monitoring LUTs
     * work on cold boot even when FALSECLR.S5P is not loaded. */
    rc = cam_v12_install_one_hook(check_only,
        FW29_VA_HOOK_ADDR, FW29_VA_HOOK_STOCK, FW29_VA_HOOK_PATCH,
        FW29_VA_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_lcd_va_hook | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_VA_STYLE_HOOK_ADDR, FW29_VA_STYLE_HOOK_STOCK, FW29_VA_STYLE_HOOK_PATCH,
        FW29_VA_STYLE_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_v12_va_style_check | 1u);
    if (rc != 0) return rc;
    rc = cam_v12_install_one_hook(check_only,
        FW29_VA_FN_HOOK_ADDR, FW29_VA_FN_HOOK_STOCK, FW29_VA_FN_HOOK_PATCH,
        FW29_VA_FN_CAVE_ADDR, (uint32_t)(uintptr_t)&cam_v12_va_fn_check | 1u);
    if (rc != 0) return rc;
    return 0;
}

// Check the full requested set before any installation. Every actual
// installation must also succeed before the slot is made visible.
static S5U_CODE int prepare_look_stages(int nr_off)
{
    for (int pass = 0; pass < 2; ++pass) {
        int rc = cam_v12_install_cinelook_hooks(pass == 0);
        if (rc) return rc;
        if (nr_off) {
            rc = cam_v12_install_nr_hooks(pass == 0);
            if (rc) return rc;
        }
    }
    return 0;
}
