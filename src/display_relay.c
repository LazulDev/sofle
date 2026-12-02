#include <string.h>
#include <zephyr/kernel.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/endpoints.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/split/central.h>
#include "display_message.h"

static void send_message(enum display_message kind, uint8_t value) {
    struct zmk_behavior_binding binding = {
        .behavior_dev = "scene", .param1 = kind, .param2 = value,
    };
    struct zmk_behavior_binding_event event = {.timestamp = k_uptime_get()};
    zmk_split_central_invoke_behavior(0, &binding, event, true);
}

static atomic_t ble_output;

bool display_uses_ble(void) {
    return atomic_get(&ble_output);
}

static int display_event(const zmk_event_t *event) {
    const struct zmk_endpoint_changed *output = as_zmk_endpoint_changed(event);
    const struct zmk_ble_active_profile_changed *profile = as_zmk_ble_active_profile_changed(event);
    const struct zmk_hid_indicators_changed *leds = as_zmk_hid_indicators_changed(event);
    static bool caps;
    if (output) {
        bool ble = output->endpoint.transport == ZMK_TRANSPORT_BLE;
        atomic_set(&ble_output, ble);
        send_message(OUTPUT, ble);
    }
    if (profile) send_message(BT_PROFILE, profile->index + 1);
    if (leds && caps != !!(leds->indicators & BIT(1))) {
        caps = !caps;
        send_message(DISPLAY_MSG_CAPS_LOCK, caps);
    }
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(display_relay, display_event);
ZMK_SUBSCRIPTION(display_relay, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(display_relay, zmk_ble_active_profile_changed);
ZMK_SUBSCRIPTION(display_relay, zmk_hid_indicators_changed);

int __real_zmk_behavior_invoke_binding(const struct zmk_behavior_binding *binding,
                                       struct zmk_behavior_binding_event event, bool pressed);

int __wrap_zmk_behavior_invoke_binding(const struct zmk_behavior_binding *binding,
                                       struct zmk_behavior_binding_event event, bool pressed) {
    int result = __real_zmk_behavior_invoke_binding(binding, event, pressed);
    if (result == 0 && pressed && !strcmp(binding->behavior_dev, DEVICE_DT_NAME(DT_NODELABEL(rgb_ug)))) {
        send_message(RGB_CHANGE, binding->param1);
    }
    return result;
}
