#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/endpoints.h>
#include <zmk/hid_indicators.h>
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

enum display_signal display_current_signal(void) {
    if (zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB) return SIG_USB;
    if (zmk_ble_active_profile_is_open()) return SIG_BT_OPEN;
    return zmk_ble_active_profile_is_connected() ? SIG_BT : SIG_BT_OFFLINE;
}

/* Re-send the host status in case the peripheral booted or reconnected. */
static void sync_host_status(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(host_status_work, sync_host_status);

static void sync_host_status(struct k_work *work) {
    send_message(SIG_UPDATE, display_current_signal());
    send_message(CAPS_SYNC, !!(zmk_hid_indicators_get_current_profile() & BIT(1)));
    k_work_reschedule(&host_status_work, K_SECONDS(5));
}

static int init_host_status(void) {
    k_work_schedule(&host_status_work, K_SECONDS(1));
    return 0;
}
SYS_INIT(init_host_status, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

static int display_event(const zmk_event_t *event) {
    const struct zmk_endpoint_changed *output = as_zmk_endpoint_changed(event);
    const struct zmk_ble_active_profile_changed *profile = as_zmk_ble_active_profile_changed(event);
    const struct zmk_hid_indicators_changed *leds = as_zmk_hid_indicators_changed(event);
    static bool caps;
    if (output || profile) k_work_reschedule(&host_status_work, K_NO_WAIT);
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
