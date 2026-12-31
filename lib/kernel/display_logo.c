void kernel_boot_splash(uint32_t *vram, uint32_t screen_w, uint32_t screen_h, uint32_t pitch_bytes) {
    hideo_fb_t fb = {
        .buffer       = vram,
        .width        = screen_w,
        .height       = screen_h,
        .pitch_pixels = pitch_bytes >> 2 /* Fast divide by 4 */
    };

    uint32_t center_x = (screen_w - LOGO_WIDTH) >> 1;
    uint32_t center_y = (screen_h - LOGO_HEIGHT) >> 1;

    /* Draw white logo with transparent background */
    hideo_logo_draw(&fb, center_x, center_y, 0x00FFFFFF, 0x00000000, 1);

    /* ... boot initialization tasks ... */

    /* Erase only the 16x16 logo region when ready */
    hideo_logo_hide(&fb, center_x, center_y, 0x00000000);
}
