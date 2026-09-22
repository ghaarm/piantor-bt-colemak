/* SPDX-License-Identifier: MIT */

#define DT_DRV_COMPAT zmk_behavior_meh_scroll

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/modifiers.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/hid.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

#define MEH_MODS (MOD_LCTL | MOD_LALT | MOD_LSFT)

struct meh_scroll_config {
    struct zmk_behavior_binding key;
    struct zmk_behavior_binding scroll;
};

struct meh_scroll_data {
    bool pressed;
    bool scrolling;
};

/* Keep Meh masked until both scroll keys have been released. */
static unsigned int active_scrolls;

static void stop_masking(void) {
    if (--active_scrolls == 0) {
        zmk_hid_masked_modifiers_clear();
        zmk_endpoints_send_report(HID_USAGE_KEY);
    }
}

static int meh_scroll_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct meh_scroll_config *cfg = dev->config;
    struct meh_scroll_data *data = dev->data;

    if (data->pressed) {
        return -ENOTSUP;
    }

    data->pressed = true;
    /* Match the existing Meh keys exactly; preserve other modifier shortcuts. */
    data->scrolling = zmk_hid_get_explicit_mods() == MEH_MODS;
    if (data->scrolling && active_scrolls++ == 0) {
        zmk_hid_masked_modifiers_set(MEH_MODS);
        /* Mouse reports do not carry keyboard modifiers: send this separately. */
        zmk_endpoints_send_report(HID_USAGE_KEY);
    }

    int err = zmk_behavior_invoke_binding(data->scrolling ? &cfg->scroll : &cfg->key,
                                          event, true);
    if (err < 0) {
        if (data->scrolling) {
            stop_masking();
        }
        data->pressed = false;
    }
    return err;
}

static int meh_scroll_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct meh_scroll_config *cfg = dev->config;
    struct meh_scroll_data *data = dev->data;

    if (!data->pressed) {
        return -ENOTSUP;
    }

    /* Release the selected behavior even if Meh was released before P/F. */
    int err = zmk_behavior_invoke_binding(data->scrolling ? &cfg->scroll : &cfg->key,
                                          event, false);
    if (data->scrolling) {
        stop_masking();
    }
    data->pressed = false;
    return err;
}

static const struct behavior_driver_api meh_scroll_api = {
    .binding_pressed = meh_scroll_pressed,
    .binding_released = meh_scroll_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define MEH_BINDING(n, idx)                                                                         \
    {                                                                                             \
        .behavior_dev = DEVICE_DT_NAME(DT_INST_PHANDLE_BY_IDX(n, bindings, idx)),                    \
        .param1 = DT_INST_PHA_BY_IDX(n, bindings, idx, param1),                                     \
    }

#define MEH_SCROLL_INST(n)                                                                         \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, bindings) == 2, "Meh scroll requires two bindings");           \
    static const struct meh_scroll_config meh_scroll_config_##n = {                                \
        .key = MEH_BINDING(n, 0),                                                                  \
        .scroll = MEH_BINDING(n, 1),                                                               \
    };                                                                                            \
    static struct meh_scroll_data meh_scroll_data_##n;                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &meh_scroll_data_##n, &meh_scroll_config_##n,              \
                            POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &meh_scroll_api);

DT_INST_FOREACH_STATUS_OKAY(MEH_SCROLL_INST)

#endif
