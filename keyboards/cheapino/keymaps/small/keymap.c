// Copyright 2026 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "keymap.h"
#include "cheapino.h"
#include "print.h"
#include "usb_util.h"

#if __has_include("env.h")
#include "env.h"
#endif

#ifndef PASSWORD
#define PASSWORD ""
#endif

/** Caps / _GAME / _QWT / Windows-mode status LED (single WS2812); default is off.
 *  Pass explicit \p layers from layer_state_set_user: global layer_state is
 *  updated only after that hook returns, so reading layer_state there is stale.
 */
static void cheapino_rgb_status_sync_from(layer_state_t layers) {
#ifdef RGBLIGHT_ENABLE
    // quantum_init() calls layer_state_set_user() before rgblight_init().
    if (!is_rgblight_initialized) {
        return;
    }
    if (host_keyboard_led_state().caps_lock) {
        rgblight_enable_noeeprom();
        rgblight_sethsv_noeeprom(0, 0, CHEAPINO_RGB_STATUS_VAL); // white
        return;
    }
    if (layer_state_cmp(layers, _QWT)) {
        rgblight_enable_noeeprom();
        rgblight_sethsv_noeeprom(170, 255, CHEAPINO_RGB_STATUS_VAL); // blue
        return;
    }
    if (layer_state_cmp(layers, _GAMQ)) {
        rgblight_enable_noeeprom();
        rgblight_sethsv_noeeprom(0, 255, CHEAPINO_RGB_GAMQ_VAL); // bright red
        return;
    }
    if (layer_state_cmp(layers, _GAME) || layer_state_cmp(layers, _NMG) || layer_state_cmp(layers, _NMGQ)) {
        rgblight_enable_noeeprom();
        rgblight_sethsv_noeeprom(0, 255, CHEAPINO_RGB_GAME_VAL); // dim red
        return;
    }
    if (!keymap_config.swap_lctl_lgui) {
        rgblight_enable_noeeprom();
        rgblight_sethsv_noeeprom(85, 255, CHEAPINO_RGB_WIN_VAL); // faint green (Windows)
        return;
    }
    rgblight_sethsv_noeeprom(0, 0, 0);
#endif
}

static void cheapino_rgb_status_sync(void) {
    cheapino_rgb_status_sync_from(layer_state);
}

/** True while game layers force Ctrl↔GUI swap off; previous flag kept for restore. */
static bool game_swap_overridden;
static bool saved_swap_lctl_lgui;

static inline bool is_mac(void) {
    return keymap_config.swap_lctl_lgui;
}

static bool cheapino_is_game_layer(layer_state_t layers) {
    return layer_state_cmp(layers, _GAME) || layer_state_cmp(layers, _GAMQ) || layer_state_cmp(layers, _NMG) || layer_state_cmp(layers, _NMGQ);
}

/** Disable Mac Ctrl↔GUI swap on game layers so LCTL/LSFT/LALT send as-is. */
static void cheapino_game_swap_sync(layer_state_t layers) {
    if (cheapino_is_game_layer(layers)) {
        if (!game_swap_overridden) {
            saved_swap_lctl_lgui         = keymap_config.swap_lctl_lgui;
            keymap_config.swap_lctl_lgui = false;
            game_swap_overridden         = true;
        }
    } else if (game_swap_overridden) {
        keymap_config.swap_lctl_lgui = saved_swap_lctl_lgui;
        game_swap_overridden         = false;
    }
}

#ifdef CHEAPINO_BOOT_LED_DIAG
static bool cheapino_boot_diag_done;
#endif

void keyboard_post_init_user(void) {
#ifdef CHEAPINO_BOOT_LED_DIAG
    cheapino_boot_diag_done = false;
    cheapino_boot_led_show(1);
#endif

    // OS mode: only LCTL↔LGUI. Keep right mods and LALT unswapped.
    eeconfig_read_keymap(&keymap_config);
    keymap_config.swap_ralt_rgui = false;
    keymap_config.swap_rctl_rgui = false;
    keymap_config.swap_lalt_lgui = false;
    keymap_config.swap_lctl_lgui = true;
    eeconfig_update_keymap(&keymap_config);

#ifdef CHEAPINO_BOOT_LED_DIAG
    cheapino_boot_led_show(2);
    cheapino_boot_led_show(3);
#endif
}

void housekeeping_task_user(void) {
#ifdef CHEAPINO_BOOT_LED_DIAG
    if (!cheapino_boot_diag_done && usb_connected_state()) {
        cheapino_boot_diag_done = true;
        cheapino_boot_led_usb_ok();
        cheapino_rgb_status_sync();
    }
#else
    static bool boot_status_synced;
    if (!boot_status_synced) {
        boot_status_synced = true;
        cheapino_rgb_status_sync();
    }
#endif
}

layer_state_t layer_state_set_user(layer_state_t state) {
#ifdef CHEAPINO_BOOT_LED_DIAG
    if (!cheapino_boot_diag_done) {
        return state;
    }
#endif
    cheapino_game_swap_sync(state);
    cheapino_rgb_status_sync_from(state);
    return state;
}

bool led_update_user(led_t led_state) {
#ifdef CHEAPINO_BOOT_LED_DIAG
    if (!cheapino_boot_diag_done) {
        return true;
    }
#endif
    cheapino_rgb_status_sync();
    return true;
}

// Helper: Alt+Tab on Win, Cmd+Tab on Mac (swap_lctl_lgui).
static void tap_alt_tab(void) {
    if (!is_mac()) {
        SEND_STRING(SS_DOWN(X_LALT) SS_TAP(X_TAB) SS_UP(X_LALT));
    } else {
        SEND_STRING(SS_DOWN(X_LGUI) SS_TAP(X_TAB) SS_UP(X_LGUI));
    }
}

static void register_app_switch_mod(void) {
    register_code(is_mac() ? KC_LGUI : KC_LALT);
}

static void unregister_app_switch_mod(void) {
    unregister_code(is_mac() ? KC_LGUI : KC_LALT);
}

enum {
    SFT_SPC_SINGLE_TAP,
    SFT_SPC_SINGLE_HOLD,
    SFT_SPC_DOUBLE_TAP,
};

static int sft_spc_tap_state;

static void sft_spc_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (state->pressed) {
            sft_spc_tap_state = SFT_SPC_SINGLE_HOLD;
            register_mods(MOD_BIT(KC_LSFT));
        } else {
            sft_spc_tap_state = SFT_SPC_SINGLE_TAP;
            tap_code(KC_SPACE);
        }
    } else {
        sft_spc_tap_state = SFT_SPC_DOUBLE_TAP;
        tap_alt_tab();
    }
}

static void sft_spc_reset(tap_dance_state_t *state, void *user_data) {
    if (sft_spc_tap_state == SFT_SPC_SINGLE_HOLD) {
        unregister_mods(MOD_BIT(KC_LSFT));
    }
    sft_spc_tap_state = 0;
}

tap_dance_action_t tap_dance_actions[] = {
    [TD_ESC_L]   = ACTION_TAP_DANCE_DOUBLE(DV_L, KC_ESC),
    [TD_ENT_S]   = ACTION_TAP_DANCE_DOUBLE(DV_S, KC_ENT),
    [TD_TAB_A]   = ACTION_TAP_DANCE_DOUBLE(DV_A, KC_TAB),
    [TD_SFT_SPC] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, sft_spc_finished, sft_spc_reset),
};

// Used to extract the basic tapping keycode from a dual-role key.
#define GET_TAP_KC(dual_role_key) dual_role_key & 0xFF

uint16_t last_keycode  = KC_NO;
uint8_t  last_modifier = 0;
uint8_t  mod_state;
uint8_t  oneshot_mod_state;

typedef struct {
    uint16_t tap;
    uint16_t hold;
    uint16_t held;
} tap_dance_tap_hold_t;

void process_repeat_key(uint16_t keycode, const keyrecord_t *record) {
    if (keycode != REPEAT) {
        switch (keycode) {
            case QK_DEF_LAYER ... QK_DEF_LAYER_MAX:
            case QK_MOMENTARY ... QK_MOMENTARY_MAX:
            case QK_LAYER_MOD ... QK_LAYER_MOD_MAX:
            case QK_ONE_SHOT_LAYER ... QK_ONE_SHOT_LAYER_MAX:
            case QK_TOGGLE_LAYER ... QK_TOGGLE_LAYER_MAX:
            case QK_TO ... QK_TO_MAX:
            case QK_LAYER_TAP_TOGGLE ... QK_LAYER_TAP_TOGGLE_MAX:
                return;
        }

        last_modifier = oneshot_mod_state > mod_state ? oneshot_mod_state : mod_state;
        switch (keycode) {
            case QK_LAYER_TAP ... QK_LAYER_TAP_MAX:
            case QK_MOD_TAP ... QK_MOD_TAP_MAX:
                if (record->event.pressed) {
                    last_keycode = GET_TAP_KC(keycode);
                }
                break;
            case QK_TAP_DANCE ... QK_TAP_DANCE_MAX:
                if (record->event.pressed) {
                    tap_dance_action_t *action   = &tap_dance_actions[TD_INDEX(keycode)];
                    tap_dance_tap_hold_t *tap_hold = (tap_dance_tap_hold_t *)action->user_data;
                    last_keycode                 = tap_hold->tap;
                }
                break;
            default:
                if (record->event.pressed) {
                    last_keycode = keycode;
                }
                break;
        }
    } else if (record->event.pressed) {
        register_mods(last_modifier);
        register_code16(last_keycode);
    } else {
        unregister_code16(last_keycode);
        unregister_mods(last_modifier);
    }
}

static bool intab = false;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef CONSOLE_ENABLE
    uprintf("KL: kc: 0x%04X, col: %2u, row: %2u, pressed: %u, time: %5u, int: %u, count: %u\n", keycode, record->event.key.col, record->event.key.row, record->event.pressed, record->event.time, record->tap.interrupted, record->tap.count);
#endif

    switch (keycode) {
        case XX_M:
            if (!record->tap.count && record->event.pressed) {
                tap_code16(KC_RBRC);
                return false;
            }
            break;
        case XX_ESC:
            if (!record->tap.count && record->event.pressed) {
                tap_code16(keymap_config.swap_lctl_lgui ? C(S(KC_1)) : KC_PSCR);
                return false;
            }
            break;
        case XX_ENT:
            if (!record->tap.count && record->event.pressed) {
                tap_code16(keymap_config.swap_lctl_lgui ? G(KC_ENT) : C(KC_ENT));
                return false;
            }
            break;
        case SYS_U:
        case SYS_H:
        case SYS_KC_H:
        case SYS_KC_N:
        case SYSL_U:
        case SYSL_KC_U:
            if (!record->event.pressed && intab) {
                intab         = false;
                last_keycode  = KC_TAB;
                last_modifier = is_mac() ? MOD_MASK_GUI : MOD_MASK_ALT;
                unregister_app_switch_mod();
                // Drop nav overlays only — layer_clear() would wipe _QWT back to Dvorak.
                layer_off(_SYSTAB);
                layer_off(_SYSQ);
                layer_off(_SYS);
                return false;
            }
            break;
        case XXX_TAB:
            if (record->event.pressed && !(MOD_BIT(KC_RCTL) & get_mods()) && !(MOD_BIT(KC_LSFT) & get_mods())) {
                if (!intab) {
                    intab = true;
                    register_app_switch_mod();
                    tap_code16(KC_TAB);
                    return false;
                }
            }
            break;
        case XX_TAB:
            if (record->tap.count && record->event.pressed) {
                tap_code16(KC_TAB);
                last_keycode       = KC_TAB;
                mod_state          = get_mods();
                oneshot_mod_state  = get_oneshot_mods();
            } else if (record->event.pressed) {
                if (!intab) {
                    intab = true;
                    register_app_switch_mod();
                    tap_code16(KC_TAB);
                }
            }
            return false;
        case CPY_PST:
            if (record->tap.count && record->event.pressed) {
                tap_code16(is_mac() ? G(DV_C) : C(DV_C));
            } else if (record->event.pressed) {
                tap_code16(is_mac() ? G(DV_V) : C(DV_V));
            }
            return false;
        case KC_LCTL:
            if (!record->event.pressed && is_oneshot_layer_active()) {
                clear_oneshot_layer_state(ONESHOT_OTHER_KEY_PRESSED);
            }
            break;
        case ALT_TAB:
            if (record->event.pressed) {
                if (!is_mac()) {
                    SEND_STRING(SS_DOWN(X_LALT));
                } else {
                    SEND_STRING(SS_DOWN(X_LGUI));
                }
                SEND_STRING(SS_TAP(X_TAB));
            } else {
                if (!is_mac()) {
                    SEND_STRING(SS_UP(X_LALT));
                } else {
                    SEND_STRING(SS_UP(X_LGUI));
                }
            }
            break;
    }

    process_repeat_key(keycode, record);
    mod_state         = get_mods();
    oneshot_mod_state = get_oneshot_mods();

    return true;
}

void leader_end_user(void) {
    if (leader_sequence_one_key(DV_P)) {
        send_string_with_delay(PASSWORD, 50);
    } else if (leader_sequence_one_key(DV_L)) {
        tap_code16(C(A(KC_DEL)));
    } else if (leader_sequence_one_key(TD(TD_ESC_L))) {
        tap_code16(C(A(KC_DEL)));
    } else if (leader_sequence_one_key(DV_S)) {
        tap_code(KC_MPLY);
    } else if (leader_sequence_one_key(DV_N)) {
        tap_code(KC_MNXT);
    } else if (leader_sequence_one_key(DV_H)) {
        tap_code(MS_BTN4);
    } else if (leader_sequence_one_key(DV_T)) {
        tap_code(KC_MUTE);
    } else if (leader_sequence_one_key(REPEAT) || leader_sequence_one_key(MS_BTN1) || leader_sequence_one_key(CTL_BSPC) || leader_sequence_one_key(KC_BSPC)) {
        eeconfig_read_keymap(&keymap_config);
        keymap_config.swap_ralt_rgui = false;
        keymap_config.swap_rctl_rgui = false;
        keymap_config.swap_lalt_lgui = false;
        keymap_config.swap_lctl_lgui = !keymap_config.swap_lctl_lgui;
        eeconfig_update_keymap(&keymap_config);
        if (game_swap_overridden) {
            saved_swap_lctl_lgui         = keymap_config.swap_lctl_lgui;
            keymap_config.swap_lctl_lgui = false;
        }
        cheapino_rgb_status_sync();
    } else if (leader_sequence_one_key(OSL(_AL2))) {
        layer_on(_GAME);
    } else if (leader_sequence_one_key(KC_RALT)) {
        layer_on(_GAMQ);
    } else if (leader_sequence_one_key(DV_Q) || leader_sequence_one_key(KC_SPACE) || leader_sequence_one_key(SFT_SPC)) {
        layer_on(_QWT);
    } else if (leader_sequence_one_key(QK_LEAD)) {
        tap_code(KC_ESC);
    }
}
