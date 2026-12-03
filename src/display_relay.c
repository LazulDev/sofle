#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/endpoints.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>
#include <zmk/events/layer_state_changed.h>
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

#define COLEMAK_LAYER DT_NODE_CHILD_IDX(DT_PATH(keymap, layer_1))
#define DVRAK_LAYER DT_NODE_CHILD_IDX(DT_PATH(keymap, layer_2))

static enum write_distribution current_distribution(void) {
    if (zmk_keymap_layer_active(DVRAK_LAYER)) return DIST_DVRAK;
    if (zmk_keymap_layer_active(COLEMAK_LAYER)) return DIST_COLEMAK;
    return DIST_ISO;
}

/* Re-send the host status in case the peripheral booted or reconnected. */
static void sync_host_status(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(host_status_work, sync_host_status);

static void sync_host_status(struct k_work *work) {
    send_message(SIG_UPDATE, display_current_signal());
    send_message(CAPS_SYNC, !!(zmk_hid_indicators_get_current_profile() & BIT(1)));
    send_message(DISTRIBUTION_SYNC, current_distribution());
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
    const struct zmk_layer_state_changed *layer = as_zmk_layer_state_changed(event);
    static bool caps;
    if (layer && (layer->layer == COLEMAK_LAYER || layer->layer == DVRAK_LAYER)) {
        /* Let the layer transition complete before reading the active distribution. */
        k_work_reschedule(&host_status_work, K_MSEC(20));
    }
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
ZMK_SUBSCRIPTION(display_relay, zmk_layer_state_changed);
