/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "desktop-session-v1.h"
#include "desktop-shell-v1.h"

int main(void)
{
    uint8_t pixels[320u * 200u * 4u];
    const uint8_t wire[24] = {
        2u,0u,0u,0u, 10u,0u,0u,0u, 10u,0u,0u,0u,
        2u,0u,0u,0u, 1u,0u,0u,0u, 0x11u,0x22u,0x33u,0xffu
    };
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x900000), sizeof(pixels), 320u, 200u, 320u * 4u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_arm64_framebuffer_window_mapping_t mapping;
    nusantara_arm64_desktop_session_v1_t session;
    nusantara_arm64_desktop_bridge_result_t result;

    memset(pixels, 0, sizeof(pixels));
    memset(&mapping, 0, sizeof(mapping));
    memset(&session, 0xa5, sizeof(session));
    mapping.active = 1;
    mapping.mapping.pixel_virtual = (uint64_t)(uintptr_t)pixels;
    mapping.mapping.physical_base = fb.physical_base;
    mapping.mapping.byte_length = fb.byte_length;
    mapping.mapping.mapped_length = fb.byte_length;
    mapping.mapping.mapped_pages = 63u;

    assert(nusantara_arm64_desktop_session_open_v1(&session, &fb, &mapping) ==
           NUSANTARA_ARM64_DESKTOP_SESSION_OK);
    assert(session.active == 1u && session.surface.active == 1);
    assert(nusantara_arm64_desktop_session_submit_v1(
        &session, &fb, &mapping, wire, sizeof(wire), 1u, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_OK);
    assert(result.commands_processed == 1u && result.pixels_written == 2u);
    assert(nusantara_arm64_desktop_shell_render_v1(
        &session, &fb, &mapping, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_OK);
    assert(result.commands_processed > 6u && result.pixels_written > 100u);
    {
        size_t title_pixel = 11u * fb.stride + 16u * 4u;
        size_t wallpaper_pixel = 40u * fb.stride;
        assert(pixels[title_pixel] == 0xffu &&
               pixels[title_pixel + 1u] == 0xffu &&
               pixels[title_pixel + 2u] == 0xffu);
        assert(pixels[wallpaper_pixel] == 60u &&
               pixels[wallpaper_pixel + 1u] == 38u &&
               pixels[wallpaper_pixel + 2u] == 24u);
        /* The app tile label is Indonesian: BERKAS. */
        {
            size_t berkas_pixel = 99u * fb.stride + 20u * 4u;
            assert(pixels[berkas_pixel] == 0xffu &&
                   pixels[berkas_pixel + 1u] == 0xffu &&
                   pixels[berkas_pixel + 2u] == 0xffu);
        }
    }
    {
        size_t offset = 10u * fb.stride + 10u * 4u;
        assert(pixels[offset] == 0x33u && pixels[offset + 1u] == 0x22u &&
               pixels[offset + 2u] == 0x11u && pixels[offset + 3u] == 0xffu);
    }

    /* An unmapped or recovery-required framebuffer must never be written. */
    mapping.active = 0;
    assert(nusantara_arm64_desktop_session_submit_v1(
        &session, &fb, &mapping, wire, sizeof(wire), 1u, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH);
    mapping.active = 1;
    mapping.requires_page_table_rebuild = 1;
    assert(nusantara_arm64_desktop_session_submit_v1(
        &session, &fb, &mapping, wire, sizeof(wire), 1u, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH);
    mapping.requires_page_table_rebuild = 0;

    /* A changed descriptor cannot be used to redirect a live session. */
    {
        nusantara_arm64_fdt_framebuffer_t wrong = fb;
        wrong.physical_base += 4096u;
        assert(nusantara_arm64_desktop_session_submit_v1(
            &session, &wrong, &mapping, wire, sizeof(wire), 1u, &result) ==
            NUSANTARA_ARM64_DESKTOP_SESSION_MAPPING_MISMATCH);
    }

    assert(nusantara_arm64_desktop_session_submit_v1(
        &session, &fb, &mapping, wire, sizeof(wire) - 1u, 1u, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_WIRE_ERROR);
    assert(result.commands_processed == 0u && result.pixels_written == 0u);

    assert(nusantara_arm64_desktop_session_close_v1(&session) ==
           NUSANTARA_ARM64_DESKTOP_SESSION_OK);
    assert(session.active == 0u && session.surface.active == 0);
    assert(nusantara_arm64_desktop_session_submit_v1(
        &session, &fb, &mapping, wire, sizeof(wire), 1u, &result) ==
        NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE);
    assert(nusantara_arm64_desktop_session_close_v1(&session) ==
           NUSANTARA_ARM64_DESKTOP_SESSION_INACTIVE);
    return 0;
}
