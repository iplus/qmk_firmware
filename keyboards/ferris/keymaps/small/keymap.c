#include QMK_KEYBOARD_H
#include "keymap_dvorak.h"
#include "quantum.h"
#include "process_combo.h"
#include "print.h"

// #include "env.h"

enum ferris_layers {
  _AL1,
  _AL2,
  _SML,
  _SMR,
  _NUM,
  _FUN,
  _SYSTAB,
  _SYS,
  _QWT,
  _GAME,
  _GAMQ,
  _NMG,
  _NMGQ,
  _SYSQ, // SYSTAB-like nav for _QWT (Alt-Tab via XXX_TAB)
  _SMLQ, // right-hand symbols for QWERTY OS
  _SMRQ, // left-hand symbols for QWERTY OS
  _AL2Q, // oneshot AL2 for QWERTY OS
};

/** True while game layers force Ctrl↔GUI swap off; previous flag kept for restore. */
static bool game_swap_overridden;
static bool saved_swap_lctl_lgui;

static inline bool is_mac(void) {
    return keymap_config.swap_lctl_lgui;
}

static bool ferris_is_game_layer(layer_state_t layers) {
    return layer_state_cmp(layers, _GAME) || layer_state_cmp(layers, _GAMQ) || layer_state_cmp(layers, _NMG) || layer_state_cmp(layers, _NMGQ);
}

/** Disable Mac Ctrl↔GUI swap on game layers so LCTL/LSFT/LALT send as-is. */
static void ferris_game_swap_sync(layer_state_t layers) {
    if (ferris_is_game_layer(layers)) {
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

void keyboard_post_init_user(void) {
    // OS mode: only LCTL↔LGUI. Keep right mods and LALT unswapped.
    eeconfig_read_keymap(&keymap_config);
    keymap_config.swap_ralt_rgui = false;
    keymap_config.swap_rctl_rgui = false;
    keymap_config.swap_lalt_lgui = false;
    keymap_config.swap_lctl_lgui = true;
    eeconfig_update_keymap(&keymap_config);

#ifdef CONSOLE_ENABLE
    // Customise these values to desired behaviour
    debug_enable   = true;
    //debug_matrix   = true;
    debug_keyboard = true;
    // debug_mouse=true;
#endif
}

layer_state_t layer_state_set_user(layer_state_t state) {
    ferris_game_swap_sync(state);
    return state;
}

#define XX_M LT(0, DV_M)
#define XX_ENT LT(_SYS, KC_ENT)
#define XX_TAB LT(_SYS, KC_TAB)
#define XXX_TAB LT(_SYSTAB, KC_TAB)
#define XX_ESC LT(_SYS, KC_ESC)
#define SYS_U LT(_SYS, DV_U)
#define SYSL_U LT(_SYSTAB, DV_U)
#define SYS_K LT(_SYS, DV_K)
#define SYS_H LT(_SYS, DV_H)
#define SYS_N LT(_SYS, DV_N)
#define CPY_PST LT(_SYS, KC_NO)
// SFT_SPC: tap = Space, hold = Shift, double-tap = Alt+Tab
#define SFT_SPC TD(TD_SFT_SPC)
#define SFT_QUOT LSFT_T(DV_QUOT)
#define CTL_COMM RCTL_T(DV_COMM)
#define CTL_BSPC LCTL_T(MS_BTN1)
#define GUI_DOT RGUI_T(DV_DOT)
#define ALT_P RALT_T(DV_P)
#define ALT_G RALT_T(DV_G)
#define GUI_C RGUI_T(DV_C)
#define CTL_R RCTL_T(DV_R)
#define SMR_E LT(_SMR, DV_E)
#define SML_T LT(_SML, DV_T)
#define NUM_A LT(_NUM, DV_A)
#define NUM_O LT(_NUM, DV_O)
#define FUN_A LT(_FUN, DV_A)
#define FUN_KC_A LT(_FUN, KC_A)
#define NUM_KC_O LT(_NUM, KC_O)
#define SMR_KC_E LT(_SMRQ, KC_E)
#define SYSL_KC_U LT(_SYSQ, KC_U)
#define SML_KC_T LT(_SMLQ, KC_T)
#define SYS_KC_H LT(_SYS, KC_H)
#define SYS_KC_N LT(_SYS, KC_N)
#define SYS_KC_K LT(_SYS, KC_K)
#define SFT_KC_SCLN LSFT_T(KC_SCLN)
#define CTL_KC_COMM RCTL_T(KC_COMM)
#define GUI_KC_DOT RGUI_T(KC_DOT)
#define ALT_KC_P RALT_T(KC_P)
#define ALT_KC_G RALT_T(KC_G)
#define GUI_KC_C RGUI_T(KC_C)
#define CTL_KC_R RCTL_T(KC_R)

enum custom_keycodes {
    REPEAT = SAFE_RANGE,
    ALT_TAB
};

enum {
    TD_ESC_L,
    TD_ENT_S,
    TD_TAB_A,
    TD_SFT_SPC
};


#define XX_L TD(TD_ESC_L)
#define XX_S TD(TD_ENT_S)
#define XX_TAB_A TD(TD_TAB_A)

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
    SFT_SPC_DOUBLE_TAP
};

static int sft_spc_tap_state;

static bool suppress_sft_spc_tap;

static void sft_spc_finished(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        if (state->pressed) {
            sft_spc_tap_state = SFT_SPC_SINGLE_HOLD;
            register_mods(MOD_BIT(KC_LSFT));
        } else {
            sft_spc_tap_state = SFT_SPC_SINGLE_TAP;
            // Leader already recorded SFT_SPC (tap-dance keycode ≠ KC_SPACE).
            if (suppress_sft_spc_tap || leader_sequence_active()) {
                suppress_sft_spc_tap = false;
                return;
            }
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
    // Tap once for Escape, twice for Caps Lock
    [TD_ESC_L] = ACTION_TAP_DANCE_DOUBLE(DV_L, KC_ESC),
    [TD_ENT_S] = ACTION_TAP_DANCE_DOUBLE(DV_S, KC_ENT),
    [TD_TAB_A] = ACTION_TAP_DANCE_DOUBLE(DV_A, KC_TAB),
    [TD_SFT_SPC] = ACTION_TAP_DANCE_FN_ADVANCED(NULL, sft_spc_finished, sft_spc_reset)
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
  /*
  [_] = LAYOUT(
    _______, _______, _______, _______, XXXXXXX,      XXXXXXX, _______, _______, _______, _______,
    _______, _______, _______, _______, XXXXXXX,      XXXXXXX, _______, _______, _______, _______,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 _______, _______,  _______, _______
  ),
  */
  [_AL1] = LAYOUT(
    SFT_QUOT   , CTL_COMM, GUI_DOT, ALT_P  , DV_Y,        DV_F   , ALT_G  , GUI_C  , CTL_R  , DV_L,
    FUN_A      , NUM_O   , SMR_E  , SYSL_U , DV_I,        DV_D   , SYS_H  , SML_T  , SYS_N   , DV_S,
    DV_SCLN    , DV_Q    , DV_J   , DV_K   , DV_X,        DV_B   , XX_M   , DV_W   , DV_V   , DV_Z,
                                CTL_BSPC, SFT_SPC,  OSL(_AL2), QK_LEAD
  ),
  [_AL2] = LAYOUT(
    KC_LBRC, DV_X   , DV_I   , DV_Y   , XXXXXXX,      XXXXXXX, DV_F   , DV_D   , DV_B   , KC_QUOT,
    DV_SCLN, DV_Q   , DV_J   , SYS_K  , XXXXXXX,      XXXXXXX, XX_M   , DV_W   , DV_V   , DV_Z,
    DV_DLR , DV_EXLM, DV_AMPR, DV_BSLS, XXXXXXX,      XXXXXXX, DV_SLSH, DV_HASH, DV_AT  , DV_PERC,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_SML] = LAYOUT(
    DV_LBRC, DV_RBRC, DV_LCBR, DV_RCBR, XXXXXXX,      XXXXXXX, DV_PLUS, XXXXXXX, DV_ASTR, DV_DOT ,
    DV_LABK, DV_RABK, DV_LPRN, DV_RPRN, XXXXXXX,      XXXXXXX, DV_MINS, _______, DV_SLSH, DV_EQL ,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_SMR] = LAYOUT(
    DV_SCLN, DV_CIRC, XXXXXXX, DV_GRV , XXXXXXX,      XXXXXXX, DV_HASH, DV_AT  , DV_PERC, DV_SLSH,
    KC_TAB , DV_DLR , _______, DV_TILD, XXXXXXX,      XXXXXXX, DV_DLR , DV_EXLM, DV_AMPR, DV_BSLS,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_NUM] = LAYOUT(
    _______, KC_PDOT, MS_WHLD, MS_WHLU, XXXXXXX,      XXXXXXX, DV_5   , DV_6   , DV_7   , DV_8   ,
    KC_RCTL, _______, KC_RGUI, KC_RALT, XXXXXXX,       XXXXXXX, DV_1   , DV_2   , DV_3   , DV_4   ,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 KC_LCTL, KC_LSFT,    DV_0, DV_9
  ),
  [_FUN] = LAYOUT(
    _______, _______, MS_WHLD, MS_WHLU, XXXXXXX,      XXXXXXX, KC_F5  , KC_F6  , KC_F7  , KC_F8  ,
    _______, KC_RCTL, KC_RGUI, KC_RALT, XXXXXXX,      XXXXXXX, KC_F1  , KC_F2  , KC_F3  , KC_F4  ,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, KC_F11, KC_F12, KC_F13, KC_F14,
                                 KC_LCTL, KC_LSFT,    KC_F10, KC_F9
  ),
  [_SYSTAB] = LAYOUT(
    KC_CAPS, MS_BTN3    , CPY_PST   , XXXXXXX , XXXXXXX,      XXXXXXX, KC_DEL , KC_UP  , KC_BSPC , XX_ESC,
    XXX_TAB, MS_BTN2    , MS_BTN1   , _______ , XXXXXXX,      XXXXXXX, KC_LEFT, KC_DOWN, KC_RIGHT, XX_ENT,
    XXXXXXX, DV_Q    , XXXXXXX, XXXXXXX , XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX , XXXXXXX,
                                KC_LCTL, KC_LSFT,   KC_LGUI, KC_RALT
  ),
  [_SYS] = LAYOUT(
    KC_CAPS, KC_VOLD , KC_PGUP, KC_VOLU , XXXXXXX,      XXXXXXX, KC_DEL , KC_UP  , KC_BSPC , XX_ESC,
    KC_TAB , KC_HOME , KC_PGDN, KC_END ,  XXXXXXX,      XXXXXXX, KC_LEFT, KC_DOWN, KC_RIGHT, XX_ENT,
    XXXXXXX, XXXXXXX , XXXXXXX, XXXXXXX , XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX , XXXXXXX,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_QWT] = LAYOUT(
    SFT_KC_SCLN, CTL_KC_COMM, GUI_KC_DOT, ALT_KC_P  , KC_Y,        KC_F   , ALT_KC_G, GUI_KC_C, CTL_KC_R, KC_L,
    FUN_KC_A  , NUM_KC_O, SMR_KC_E, SYSL_KC_U  , KC_I,        KC_D   , SYS_KC_H, SML_KC_T  , SYS_KC_N, KC_S,
    KC_SCLN   , KC_Q   , KC_J  , KC_K  , KC_X,        KC_B   , KC_M   , KC_W , KC_V , KC_Z,
                                CTL_BSPC, SFT_SPC,    OSL(_AL2Q), TO(_AL1)
  ),
  // dvorak
  [_GAME] = LAYOUT(
    KC_LCTL, DV_Q, DV_W, DV_E, DV_T,              KC_I, KC_E   , KC_UP  , KC_BSPC , KC_ESC,
    KC_LSFT, DV_A, DV_S, DV_D, DV_G,              KC_H, KC_LEFT, KC_DOWN, KC_RIGHT, KC_ENT,
    KC_LALT, DV_Z, DV_X, DV_C, DV_B,              KC_N, KC_MPLY, KC_MNXT, C(DV_T) ,   KC_M,
                  LT(_NMG, DV_R), KC_SPACE,  ALT_TAB, TO(_AL1)
  ),
  [_GAMQ] = LAYOUT(
    KC_LCTL, KC_Q, KC_W, KC_E, KC_T,              KC_I, KC_STOP, KC_UP  , KC_BSPC , KC_ESC,
    KC_LSFT, KC_A, KC_S, KC_D, KC_G,              KC_H, KC_LEFT, KC_DOWN, KC_RIGHT, KC_ENT,
    KC_LALT, KC_Z, KC_X, KC_C, KC_B,              KC_N, KC_MPLY, KC_MNXT, C(KC_T) ,   KC_M,
                  LT(_NMGQ, KC_R), KC_SPACE,  ALT_TAB, TO(_AL1)
  ),
  [_NMG] = LAYOUT(
    DV_Z, KC_1 , KC_2,  KC_3,    KC_4,      XXXXXXX, _______, KC_VOLU, _______, TO(_AL1),
    KC_TAB , DV_C , DV_X,  DV_F,    DV_I,      XXXXXXX, KC_MPLY, KC_VOLD, KC_MNXT, _______,
    KC_M,    KC_F5, KC_F6, DV_Y,    DV_V  ,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 _______, _______,  _______, TG(_GAMQ)
  ),
  [_NMGQ] = LAYOUT(
    KC_Z, KC_1 , KC_2,  KC_3,    KC_4,      XXXXXXX, _______, KC_VOLU, _______, TO(_AL1),
    KC_TAB , KC_C , KC_X,  KC_F,    KC_I,      XXXXXXX, KC_MPLY, KC_VOLD, KC_MNXT, _______,
    KC_M,    KC_F5, KC_F6, KC_Y,    KC_V  ,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 _______, _______,  _______, TG(_GAMQ)
  ),
  [_SYSQ] = LAYOUT(
    KC_CAPS, MS_BTN3    , CPY_PST   , XXXXXXX , XXXXXXX,      XXXXXXX, KC_DEL , KC_UP  , KC_BSPC , XX_ESC,
    XXX_TAB, MS_BTN2    , MS_BTN1   , _______ , XXXXXXX,      XXXXXXX, KC_LEFT, KC_DOWN, KC_RIGHT, XX_ENT,
    XXXXXXX, KC_Q    , XXXXXXX, XXXXXXX , XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX , XXXXXXX,
                                KC_LCTL, KC_LSFT,   KC_LGUI, KC_RALT
  ),
  [_SMLQ] = LAYOUT(
    KC_LBRC, KC_RBRC, KC_LCBR, KC_RCBR, XXXXXXX,      XXXXXXX, KC_PLUS, XXXXXXX, KC_ASTR, KC_DOT ,
    KC_LABK, KC_RABK, KC_LPRN, KC_RPRN, XXXXXXX,      XXXXXXX, KC_MINS, _______, KC_SLSH, KC_EQL ,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_SMRQ] = LAYOUT(
    KC_SCLN, KC_CIRC, XXXXXXX, KC_GRV , XXXXXXX,      XXXXXXX, KC_HASH, KC_AT  , KC_PERC, KC_SLSH,
    KC_TAB , KC_DLR , _______, KC_TILD, XXXXXXX,      XXXXXXX, KC_DLR , KC_EXLM, KC_AMPR, KC_BSLS,
    XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,      XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
  [_AL2Q] = LAYOUT(
    KC_LBRC, KC_X   , KC_I   , KC_Y   , XXXXXXX,      XXXXXXX, KC_F   , KC_D   , KC_B   , KC_QUOT,
    KC_SCLN, KC_Q   , KC_J   , SYS_KC_K, XXXXXXX,      XXXXXXX, XX_M   , KC_W   , KC_V   , KC_Z,
    KC_DLR , KC_EXLM, KC_AMPR, KC_BSLS, XXXXXXX,      XXXXXXX, KC_SLSH, KC_HASH, KC_AT  , KC_PERC,
                                 KC_LCTL, KC_LSFT,  KC_LGUI, KC_RALT
  ),
};

enum combos {
  CMB_PLAY,
  CMB_AL1
};
const uint16_t PROGMEM combo_play[] = {DV_G, DV_C, DV_R, COMBO_END};
const uint16_t PROGMEM combo_al1[] = {DV_H, DV_T, DV_N, COMBO_END};
combo_t key_combos[COMBO_COUNT] = {
    [CMB_PLAY] = COMBO(combo_play, KC_MPLY),
    [CMB_AL1]  = COMBO(combo_al1, TO(_AL1)),
};


const key_override_t delete_key_override = ko_make_basic(MOD_MASK_CTRL, KC_BSPC, KC_DEL);
const key_override_t play_key_override = ko_make_basic(MOD_MASK_CTRL, XX_ESC, KC_MPLY);
const key_override_t volu_key_override = ko_make_basic(MOD_MASK_CTRL, KC_PGUP, KC_VOLU);
const key_override_t vold_key_override = ko_make_basic(MOD_MASK_CTRL, KC_PGDN, KC_VOLD);

// This globally defines all key overrides to be used
const key_override_t *const key_overrides[] = {
    &delete_key_override,
    &play_key_override,
    &volu_key_override,
    &vold_key_override,
};


// Used to extract the basic tapping keycode from a dual-role key.
// Example: GET_TAP_KC(MT(MOD_RSFT, KC_E)) == KC_E
#define GET_TAP_KC(dual_role_key) dual_role_key & 0xFF
uint16_t last_keycode = KC_NO;
uint8_t last_modifier = 0;

// Initialize variables holding the bitfield
// representation of active modifiers.
uint8_t mod_state;
uint8_t oneshot_mod_state;

typedef struct {
    uint16_t tap;
    uint16_t hold;
    uint16_t held;
} tap_dance_tap_hold_t;

void process_repeat_key(uint16_t keycode, const keyrecord_t *record) {
    if (keycode != REPEAT) {
        // Early return when holding down a pure layer key
        // to retain modifiers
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
                    tap_dance_action_t *action;
                    action = &tap_dance_actions[TD_INDEX(keycode)];
                    tap_dance_tap_hold_t *tap_hold = (tap_dance_tap_hold_t *)action->user_data;
                    last_keycode = tap_hold->tap;
                }
                break;
            default:
                if (record->event.pressed) {
                    last_keycode = keycode;
                }
                break;
        }
    } else { // keycode == REPEAT
        if (record->event.pressed) {
            register_mods(last_modifier);
            register_code16(last_keycode);
        } else {
            unregister_code16(last_keycode);
            unregister_mods(last_modifier);
        }
    }
}


static bool intab = false;
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
#ifdef CONSOLE_ENABLE
    uprintf("KL: kc: 0x%04X, col: %2u, row: %2u, pressed: %u, time: %5u, int: %u, count: %u\n", keycode, record->event.key.col, record->event.key.row, record->event.pressed, record->event.time, record->tap.interrupted, record->tap.count);
#endif
    switch (keycode) {
        case XX_M: // "Ь" on press, "Ъ" on hold
            if (!record->tap.count && record->event.pressed) {
                tap_code16(KC_RBRC); // Intercept hold function to send Ъ
                return false;
            }
           break;
        case XX_ESC:
            if (!record->tap.count && record->event.pressed) {
                tap_code16(keymap_config.swap_lctl_lgui ?  C(S(KC_1)) : KC_PSCR);
                return false;
            }
           break;
        case XX_ENT:
            if (!record->tap.count && record->event.pressed) {
                // on hold CTRL+ENT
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
            if (record->event.pressed && (!((MOD_BIT(KC_RCTL)) & get_mods()))) {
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
                last_keycode      = KC_TAB;
                mod_state         = get_mods();
                oneshot_mod_state = get_oneshot_mods();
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
            // swich off OSL on second press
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
    mod_state = get_mods();
    oneshot_mod_state = get_oneshot_mods();

    // automaticaly move to _AL1 when symbol from _AL2 is pressed.
    //if(!record->event.pressed && IS_LAYER_ON(_AL2) && IS_LAYER_OFF(_SYS) && keycode != OSL(_AL2) && keycode != XX_TAB) {
    //  layer_clear();
    //}

    return true;
}

void leader_end_user(void) {
    if (leader_sequence_one_key(DV_P)) {
      //send_string_with_delay(PASSWORD, 50);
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
    } else if (leader_sequence_one_key(OSL(_AL2))) {
      layer_on(_GAME);
    } else if (leader_sequence_one_key(KC_RALT)) {
      layer_on(_GAMQ);
    } else if (leader_sequence_one_key(DV_Q) || leader_sequence_one_key(KC_SPACE) || leader_sequence_one_key(SFT_SPC)) {
      if (leader_sequence_one_key(KC_SPACE) || leader_sequence_one_key(SFT_SPC)) {
        suppress_sft_spc_tap = true;
      }
      layer_on(_QWT);
    } else if (leader_sequence_one_key(QK_LEAD)) {
      tap_code(KC_ESC);
    }
}

bool leader_add_user(uint16_t keycode) {
    // Finalize immediately so tap-dance Space doesn't race the leader timeout.
    if (keycode == SFT_SPC || keycode == KC_SPACE) {
        suppress_sft_spc_tap = true;
        return true;
    }
    return false;
}
