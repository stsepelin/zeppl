#pragma once

// Bring up the FreeType-backed monochrome emoji font and attach it as the
// fallback on jbm_bold_26 / jbm_bold_33. Call once at boot, after lv_init
// has set up the LVGL filesystem layer (i.e. after bsp_display_start_*).
// Silently no-ops if FreeType isn't configured in.
//
// Implementation notes:
//   - emoji.ttf (Noto Emoji, single weight, ~0.8 MB) is embedded via
//     EMBED_FILES in main/CMakeLists.txt. We do not load from microSD.
//     Regenerate it with tools/trim_emoji_font.py.
//   - LVGL's memfs driver wraps that buffer as a virtual file, which the
//     FreeType create-font path then opens via the normal lv_fs_open API.
//   - The two jbm_bold_* fonts have `const` manually stripped from the
//     lv_font_t struct so we can write the fallback pointer here — see
//     main/CMakeLists.txt.
void emoji_font_init(void);
