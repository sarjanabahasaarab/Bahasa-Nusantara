/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "desktop-runtime-v1.h"
#include "desktop-window-renderer-v1.h"

static void kirim(nusantara_arm64_desktop_runtime_v1_t *runtime,
                  const nusantara_arm64_desktop_input_event_v1_t *event)
{
    size_t processed = 0u;
    assert(nusantara_arm64_desktop_runtime_enqueue_v1(runtime, event) ==
           NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
    assert(nusantara_arm64_desktop_runtime_pump_v1(runtime, 1u, &processed) ==
           NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
    assert(processed == 1u);
    assert(nusantara_arm64_desktop_runtime_take_redraw_v1(runtime) == 1);
    assert(nusantara_arm64_desktop_runtime_take_redraw_v1(runtime) == 0);
}

static size_t gambar(const nusantara_arm64_desktop_runtime_v1_t *runtime,
                     nusantara_arm64_desktop_draw_command_t *commands)
{
    size_t count = 0u;
    assert(nusantara_arm64_desktop_window_renderer_build_v1(
        &runtime->windows, 0u, commands,
        NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS,
        &count) == NUSANTARA_ARM64_WINDOW_RENDERER_OK);
    return count;
}

int main(void)
{
    nusantara_arm64_desktop_runtime_v1_t runtime;
    nusantara_arm64_window_config_v1_t first = {
        30, 40, 320u, 220u, 120u, 80u, 0u, 0u, 0u,
        NUSANTARA_ARM64_WINDOW_RESIZABLE
    };
    nusantara_arm64_window_config_v1_t second = {
        200, 60, 240u, 160u, 100u, 70u, 0u, 0u, 0u,
        NUSANTARA_ARM64_WINDOW_RESIZABLE
    };
    nusantara_arm64_desktop_input_event_v1_t event;
    nusantara_arm64_desktop_draw_command_t commands[
        NUSANTARA_ARM64_DESKTOP_WINDOW_RENDERER_MAX_COMMANDS
    ];
    const nusantara_arm64_window_v1_t *window;
    uint32_t first_id = 0u, second_id = 0u;
    size_t count = 0u;

    assert(nusantara_arm64_desktop_runtime_init_v1(
        &runtime, 800u, 600u, 0u) == NUSANTARA_ARM64_DESKTOP_RUNTIME_OK);
    assert(nusantara_arm64_window_create_v1(
        &runtime.windows, &first, &first_id) == NUSANTARA_ARM64_WINDOW_OK);
    assert(nusantara_arm64_window_create_v1(
        &runtime.windows, &second, &second_id) == NUSANTARA_ARM64_WINDOW_OK);
    assert(first_id != second_id && runtime.windows.active_id == second_id);

    /* Click the second window title bar: focus must flow through the runtime. */
    event.kind = NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_DOWN;
    event.code = NUSANTARA_ARM64_POINTER_BUTTON_LEFT;
    event.modifiers = 0u;
    event.x = 210;
    event.y = 70;
    kirim(&runtime, &event);
    assert(runtime.windows.active_id == second_id);
    count = gambar(&runtime, commands);
    assert(count == 14u);
    /* The focused title bar uses the active-window palette. */
    assert(commands[10].red == 34u && commands[10].green == 91u &&
           commands[10].blue == 145u);

    /* Drag the captured title bar and release it at the new location. */
    event.kind = NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_MOVE;
    event.x = 310;
    event.y = 170;
    kirim(&runtime, &event);
    event.kind = NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP;
    kirim(&runtime, &event);
    window = nusantara_arm64_window_get_v1(&runtime.windows, second_id);
    assert(window != 0 && window->x == 300 && window->y == 160);
    count = gambar(&runtime, commands);
    assert(count == 14u && commands[7].x == 302 && commands[7].y == 162);

    /* Super+Up maximizes; Super+Down restores the saved geometry. */
    event.kind = NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN;
    event.code = NUSANTARA_ARM64_KEY_ARROW_UP;
    event.modifiers = NUSANTARA_ARM64_MOD_SUPER;
    event.x = 0;
    event.y = 0;
    kirim(&runtime, &event);
    window = nusantara_arm64_window_get_v1(&runtime.windows, second_id);
    assert(window != 0 && window->state == NUSANTARA_ARM64_WINDOW_MAXIMIZED);
    count = gambar(&runtime, commands);
    assert(count == 14u && commands[8].x == 0 && commands[8].y == 0 &&
           commands[8].width == 800u && commands[8].height == 600u);

    event.code = NUSANTARA_ARM64_KEY_ARROW_DOWN;
    kirim(&runtime, &event);
    window = nusantara_arm64_window_get_v1(&runtime.windows, second_id);
    assert(window != 0 && window->state == NUSANTARA_ARM64_WINDOW_NORMAL);
    assert(window->x == 300 && window->y == 160 &&
           window->width == 240u && window->height == 160u);

    /* Alt+F4 removes the active window; renderer output must shrink. */
    event.code = NUSANTARA_ARM64_KEY_F4;
    event.modifiers = NUSANTARA_ARM64_MOD_ALT;
    kirim(&runtime, &event);
    assert(nusantara_arm64_window_get_v1(&runtime.windows, second_id) == 0);
    assert(runtime.windows.active_id == first_id);
    count = gambar(&runtime, commands);
    assert(count == 7u);
    assert(runtime.pump_count == 6u && runtime.consumed_events == 6u);
    assert(runtime.input.dispatched_events == 6u);
    return 0;
}
