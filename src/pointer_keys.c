/*
 * SPDX-License-Identifier: MIT
 *
 * Turns the key codes F16-F24 into pointer actions, whichever behavior sent
 * them (keymap, combo, hold-tap, macro):
 *
 *   F16 left click    F19 back       F21 scroll up     F23 scroll left
 *   F17 right click   F20 forward    F22 scroll down   F24 scroll right
 *   F18 middle click
 *
 * The listener consumes the key code event, so the F key never reaches the
 * host. That needs it to run BEFORE hid_listener. Listeners run in link order,
 * which is why CMakeLists.txt adds this file to the `app` target (ahead of
 * ZMK's own sources) instead of to this module's library.
 *
 * A code sent with implicit modifiers, such as LC(F16), stays a key press.
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>

#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/pointing.h>

#define DEV_MKP DEVICE_DT_NAME(DT_NODELABEL(mkp))
#define DEV_MSC DEVICE_DT_NAME(DT_NODELABEL(msc))
#define SPEED CONFIG_TORABO_POINTER_KEYS_SCROLL_SPEED

struct pointer_key {
    const char *dev;
    uint32_t param;
};

/* Indexed by usage id, starting at F16. */
static const struct pointer_key pointer_keys[] = {
    {DEV_MKP, MB1},            /* F16: left click */
    {DEV_MKP, MB2},            /* F17: right click */
    {DEV_MKP, MB3},            /* F18: middle click */
    {DEV_MKP, MB4},            /* F19: back */
    {DEV_MKP, MB5},            /* F20: forward */
    {DEV_MSC, MOVE_Y(SPEED)},  /* F21: scroll up */
    {DEV_MSC, MOVE_Y(-SPEED)}, /* F22: scroll down */
    {DEV_MSC, MOVE_X(-SPEED)}, /* F23: scroll left */
    {DEV_MSC, MOVE_X(SPEED)},  /* F24: scroll right */
};

#define FIRST_USAGE HID_USAGE_KEY_KEYBOARD_F16

BUILD_ASSERT(FIRST_USAGE + ARRAY_SIZE(pointer_keys) - 1 == HID_USAGE_KEY_KEYBOARD_F24,
             "pointer_keys must cover exactly F16-F24");

static int pointer_keys_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);

    if (ev == NULL || ev->usage_page != HID_USAGE_KEY || ev->implicit_modifiers != 0 ||
        ev->keycode < FIRST_USAGE || ev->keycode > HID_USAGE_KEY_KEYBOARD_F24) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    const struct pointer_key *key = &pointer_keys[ev->keycode - FIRST_USAGE];
    const struct zmk_behavior_binding binding = {
        .behavior_dev = key->dev,
        .param1 = key->param,
    };
    const struct zmk_behavior_binding_event event = {
        /* Outside every real key position; &mkp and &msc only log it. */
        .position = INT32_MAX,
        .timestamp = ev->timestamp,
#if IS_ENABLED(CONFIG_ZMK_SPLIT)
        .source = ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL,
#endif
    };

    zmk_behavior_invoke_binding(&binding, event, ev->state);
    return ZMK_EV_EVENT_HANDLED;
}

ZMK_LISTENER(pointer_keys, pointer_keys_listener);
ZMK_SUBSCRIPTION(pointer_keys, zmk_keycode_state_changed);
