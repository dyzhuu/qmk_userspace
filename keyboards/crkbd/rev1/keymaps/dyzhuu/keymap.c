/*
 * dyzhuu - Corne (crkbd rev1) - Colemak-DH + magic key
 *
 * Base:      Colemak-DH with GACS home-row mods (LGUI/LALT/LCTL/LSFT mirrored),
 *            `'` on top-right pinky (Miryoku pinky swap; `;` moves to Sym).
 * HRMs:      Chordal Hold + Permissive Hold + Flow Tap (Shift, Ctrl, and
 *            Bspc/Num thumb excluded).
 * Magic:     Pure QK_AREP on left-inner thumb.
 *            Alt-Repeat rules: u->e, s->c, p->t, n->k, ==>, -->, <==, ?->!
 * Layers:    NAV (L-home thumb, shared with Space) . SYM (R-inner thumb, w/ Enter)
 *            NUM (R-home thumb, shared with Bspc)  . FUN (R-reach thumb, w/ Tab)
 * Cyclotab:  OS-aware sticky-mod task switcher on Nav left-bottom
 *            middle+index. CYC_FWD is Cmd+Tab (Mac) / Alt+Tab (Windows).
 *            CYC_BCK on Mac when idle is Cmd+Grave (window-in-app cycle);
 *            when the switcher is already active it steps backward inside
 *            it. Getreuer's community module bakes the mod into a compile-
 *            time define, which would force per-OS firmware - we roll our
 *            own to keep the single-firmware property.
 * Clipboard: K_UNDO/CUT/COPY/PASTE/REDO custom keycodes emit Cmd (Mac) or
 *            Ctrl (Windows) based on detected OS. Manual override via
 *            OS_FMAC / OS_FWIN / OS_AUTO on Fun layer if detection misfires.
 * CapsWord:  t+n combo (the two HRM Shifts, cross-hand home row). Tight
 *            15ms per-combo term so it only fires on intentional two-hand
 *            chord, not on cross-hand rolling. Underscore-friendly: the
 *            w+f combo produces _ mid-word (see caps_word_press_user).
 * Master:    SPLIT_USB_DETECT + MASTER_LEFT (default). USB always into
 *            the left half; no EE_HANDS / EEPROM handedness.
 * Form:      Physically 3x6, run as 3x5 in software (outer cols = KC_NO).
 *
 * Copyright 2019 @foostan
 * Copyright 2020 Drashna Jaelre <@drashna>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include QMK_KEYBOARD_H
#include "os_detection.h"

enum layers {
    L_BASE = 0,
    L_NAV,
    L_SYM,
    L_NUM,
    L_FUN,
};

/* Home-row mods - GACS, mirrored. */
#define HR_A LGUI_T(KC_A)
#define HR_R LALT_T(KC_R)
#define HR_S LCTL_T(KC_S)
#define HR_T LSFT_T(KC_T)
#define HR_N RSFT_T(KC_N)
#define HR_E RCTL_T(KC_E)
#define HR_I RALT_T(KC_I)
#define HR_O RGUI_T(KC_O)

/* Thumbs.
 *   left-reach:  pure Esc
 *   left-home:   Space tap / Nav hold  - Miryoku default
 *   left-inner:  pure Magic (QK_AREP)
 *   right-inner: Enter tap / Sym hold
 *   right-home:  Bspc tap  / Num hold  (QUICK_TAP_TERM enables double-tap-hold repeat)
 *   right-reach: Tab tap   / Fun hold */
#define TH_MAG   QK_AREP
#define TH_SPC   LT(L_NAV, KC_SPC)
#define TH_ESC   KC_ESC
#define TH_ENT   LT(L_SYM, KC_ENT)
#define TH_BSPC  LT(L_NUM, KC_BSPC)
#define TH_TAB   LT(L_FUN, KC_TAB)

/* Outer-column blank - turns the physical 3x6 into a software 3x5. */
#define ___ KC_NO

/* Custom keycodes for OS-aware clipboard shortcuts, Cyclotab, and manual
 * OS override. All are processed in process_record_user below. */
enum custom_keycodes {
    /* Cyclotab (task switcher) - Cmd+Tab on Mac, Alt+Tab on Windows. */
    CYC_FWD = SAFE_RANGE,
    CYC_BCK,
    /* Clipboard - Cmd+X (Mac) or Ctrl+X (Windows). */
    K_UNDO,
    K_CUT,
    K_COPY,
    K_PASTE,
    K_REDO,
    /* Manual OS override, in case detected_host_os() misfires (KVM etc). */
    OS_FMAC,   /* pin to Mac */
    OS_FWIN,   /* pin to Windows */
    OS_AUTO,   /* return to detection */
    /* Shift-morphed colon: ,+. combo output. Unshifted -> ':', Shift -> ';'. */
    SH_COLN,
};

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

  /* BASE - Colemak-DH with Miryoku pinky swap: top-right = ' (KC_QUOT);
   *        ; moved to Sym. Bottom-right stays native `/` (KC_SLSH) - `?` is
   *        Shift+/ natively (portable, no Key Override). */
  [L_BASE] = LAYOUT_split_3x6_3(
    ___,     KC_Q,    KC_W,    KC_F,    KC_P,    KC_B,          KC_J,    KC_L,    KC_U,    KC_Y,    KC_QUOT, ___,
    ___,     HR_A,    HR_R,    HR_S,    HR_T,    KC_G,          KC_M,    HR_N,    HR_E,    HR_I,    HR_O,    ___,
    ___,     KC_Z,    KC_X,    KC_C,    KC_D,    KC_V,          KC_K,    KC_H,    KC_COMM, KC_DOT,  KC_SLSH, ___,
                               TH_ESC,  TH_SPC,  TH_MAG,        TH_ENT,  TH_BSPC, TH_TAB
  ),

  /* NAV - left hand owns state (clipboard, mods, app-switching),
   *       right hand owns motion (arrows, page nav, history).
   * Left top m+i: Cyclotab back / forward - promoted to the top row so
   *               the frequent app-switch verbs live on the extension
   *               reach rather than the bottom-row curl.
   * Left home:    plain GACS mods (Ctrl+arrow / Shift+arrow as home chords).
   * Left bot:     OS-aware clipboard (K_UNDO/CUT/COPY/PASTE/REDO) - moved
   *               down as a set to keep the clipboard cluster whole. Total
   *               curl load is lower here (5 rare-ish keys) than with CYC
   *               (2 burst-tapped keys) on the same row.
   * Right top:    Ins / Home / PgDn / PgUp / End.
   * Right home:   Bspc / Left / Down / Up / Right.
   * Right bot:    Del / WBAK / WFWD - browser back sits directly under the
   *               Left arrow (semantic direction match); Forward is the
   *               adjacent middle finger. Mirrors Cyclotab's index+middle
   *               shape on the other hand.
   * Held on left-home thumb (shared with Space); left hand can copy/paste
   * one-handed while the right hand mouses or drives motion. */
  [L_NAV] = LAYOUT_split_3x6_3(
    ___,     KC_NO,   CYC_BCK, CYC_FWD, KC_NO,   KC_NO,         KC_INS,  KC_HOME, KC_PGDN, KC_PGUP, KC_END,  ___,
    ___,     KC_LGUI, KC_LALT, KC_LCTL, KC_LSFT, KC_TRNS,       KC_BSPC, KC_LEFT, KC_DOWN, KC_UP,   KC_RGHT, ___,
    ___,     K_UNDO,  K_CUT,   K_COPY,  K_PASTE, K_REDO,        KC_DEL,  KC_WBAK, KC_WFWD, KC_TRNS, KC_TRNS, ___,
                               KC_TRNS, KC_TRNS, KC_TRNS,       KC_TRNS, KC_TRNS, KC_TRNS
  ),

  /* SYM - held on right-inner thumb, typed on left hand:
   *   ·  !  *  `  #
   *   \  =  (  )  @
   *   ·  [  ]  &  ·
   * = and () on home row - assignment/comparison and calls are the
   * highest-frequency primitives, so they get the strongest fingers
   * (ring for =, mid+index for parens). ` sits on top-index (natural
   * extension) rather than top-pinky - matters for regex/negation/path
   * uses of ~. Every printed key is a US Shift pair via right-hand HRM
   * Shift: `->~, =->+, \->|, [->{, ]->}. `< >` from base (Shift+, /
   * Shift+.); `:` and inverted `;` from the ,+. combo (see SH_COLN);
   * `-`/`_` from the w+f combo; `'`/`"` from base pinky + cross-hand
   * Shift; `&` on bot-index for pointer/ref-heavy code; rare `$ % ^`
   * come from Num+Shift. Right hand transparent - base HRMs stay live. */
  [L_SYM] = LAYOUT_split_3x6_3(
    ___,     KC_NO,   KC_EXLM, KC_ASTR, KC_GRV,  KC_HASH,       KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
    ___,     KC_BSLS, KC_EQL,  KC_LPRN, KC_RPRN, KC_AT,         KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
    ___,     KC_NO,   KC_LBRC, KC_RBRC, KC_AMPR, KC_NO,         KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
                              KC_TRNS,  KC_TRNS, KC_TRNS,       KC_TRNS, KC_TRNS, KC_TRNS
  ),

  /* NUM - numpad on the left hand. Shift (from right-hand HRM) turns the
   *       digit row into ! @ # $ % ^ & * ( ) - QWERTY shift pairs, native.
   * Right hand transparent -> base HRMs stay live for Ctrl/Alt+digit.
   * Left thumbs:
   *   reach (was Magic)  -> QK_LLCK for long numeric runs
   *   home  (Space+Nav)  -> KC_TRNS so Space still works between digits
   *   inner (was Esc)    -> KC_0  (Miryoku's "0 on the deprioritised inner thumb") */
  [L_NUM] = LAYOUT_split_3x6_3(
    ___,     KC_SLSH, KC_7,    KC_8,    KC_9,    KC_ASTR,       KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
    ___,     KC_MINS, KC_4,    KC_5,    KC_6,    KC_PLUS,       KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
    ___,     KC_LPRN, KC_1,    KC_2,    KC_3,    KC_RPRN,        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
                              QK_LLCK,  KC_TRNS,  KC_0,          KC_TRNS, KC_TRNS, KC_TRNS
  ),

  /* FUN - held on right-reach thumb (Tab). F-keys mirror the numpad on the
   *       LEFT hand: F7/8/9 top, F4/5/6 home, F1/2/3 bottom on ring/mid/index;
   *       F10-F12 down the inner column; media (mute/vol+/vol-) on the pinky
   *       column. Play/pause overrides Space on the left-home thumb.
   * Right hand top + home rows stay transparent so base HRMs remain live
   * for Shift+Fx / Ctrl+Fx / Alt+Fx / GUI+Fx chords. Right bottom row
   * hosts the OS override triad. QK_BOOT sits on right-pinky-top: deliberate
   * reach behind the FUN hold, grouped with the other firmware-admin keys. */
  [L_FUN] = LAYOUT_split_3x6_3(
    ___,     KC_MUTE, KC_F7,   KC_F8,   KC_F9,   KC_F10,        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, QK_BOOT, ___,
    ___,     KC_VOLU, KC_F4,   KC_F5,   KC_F6,   KC_F11,        KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, KC_TRNS, ___,
    ___,     KC_VOLD, KC_F1,   KC_F2,   KC_F3,   KC_F12,        KC_TRNS, OS_FMAC, OS_AUTO, OS_FWIN, KC_TRNS, ___,
                              KC_TRNS,  KC_MPLY, KC_TRNS,       KC_TRNS, KC_TRNS, KC_TRNS
  ),
};

/* Chordal Hold handedness map. 'L'/'R' = home-row participants,
 * '*' = excluded (thumbs and the blanked outer columns). */
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM =
    LAYOUT_split_3x6_3(
        '*', 'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R', '*',
        '*', 'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R', '*',
        '*', 'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R', '*',
                       '*', '*', '*',   '*', '*', '*'
    );

/* Magic key - Alternate Repeat rules targeting personal SFBs and arrows.
 * Return KC_TRNS to fall through to defaults (nav reversal, [<->], etc.). */
uint16_t get_alt_repeat_key_keycode_user(uint16_t keycode, uint8_t mods) {
    switch (keycode) {
        case KC_U:    return KC_E;          /* ue */
        case KC_S:    return KC_C;          /* sc */
        case KC_P:    return KC_T;          /* pt */
        case KC_N:    return KC_K;          /* nk */
        case KC_EQL:  return KC_GT;         /* => */
        case KC_MINS: return KC_GT;         /* -> */
        case KC_SLSH:
            if (mods & MOD_MASK_SHIFT) return KC_EXLM; /* ?! */
            break;
    }
    return KC_TRNS;
}

/* Turn Flow Tap off for Shift and Ctrl HRMs and the Bspc/Num thumb.
 * Shifts need to reach for caps mid-prose; Ctrls need to fire for
 * Ctrl+Bspc/arrow/A/Z/etc. right after typing; the Bspc thumb needs to
 * engage Num after a burst of typing (hold Bspc, type digit). GUI/Alt
 * keep streak protection since accidental Cmd/Win/Alt chords are the
 * most disruptive misfires. */
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record,
                           uint16_t prev_keycode) {
    switch (keycode) {
        case HR_T: case HR_N:   /* Shifts */
        case HR_S: case HR_E:   /* Ctrls  */
        case TH_BSPC:           /* Num thumb: hold-for-Num after typing */
            return 0;
    }
    return FLOW_TAP_TERM;
}

/* Don't remember Backspace, so Repeat/Magic after Bspc doesn't bulk-delete. */
bool remember_last_key_user(uint16_t keycode, keyrecord_t *record,
                            uint8_t *remembered_mods) {
    return keycode != KC_BSPC;
}

/* ============================================================
 * OS-aware behavior
 *
 * QMK's os_detection settles ~200-500ms post-USB-enumeration. During that
 * window (and if detection ever returns OS_UNSURE later), we default to
 * Mac - failing loud on Windows (Win+V opens Clipboard History, immediately
 * visible) is safer than failing silent on Mac (Ctrl+C SIGINTs a running
 * process in a terminal). Fun-layer OS_FMAC / OS_FWIN / OS_AUTO are the
 * manual override if detection is persistently wrong (KVM, weird docks).
 * ============================================================ */

typedef enum {
    OSO_AUTO,     /* trust detected_host_os() */
    OSO_MAC,      /* pinned to Mac */
    OSO_WIN,      /* pinned to Windows */
} os_override_t;

static os_override_t os_override = OSO_AUTO;

static bool is_mac_host(void) {
    switch (os_override) {
        case OSO_MAC: return true;
        case OSO_WIN: return false;
        case OSO_AUTO:
        default: break;
    }
    switch (detected_host_os()) {
        case OS_MACOS:
        case OS_IOS:
            return true;
        case OS_LINUX:
        case OS_WINDOWS:
            return false;
        case OS_UNSURE:
        default:
            return true;   /* Mac default during detection window */
    }
}

/* Emit a chord with the OS-appropriate primary modifier (Cmd on Mac,
 * Ctrl on Windows). Used for clipboard shortcuts. */
static void tap_primary(uint16_t key) {
    uint16_t mod = is_mac_host() ? KC_LGUI : KC_LCTL;
    register_code(mod);
    tap_code(key);
    unregister_code(mod);
}

/* ============================================================
 * Cyclotab - OS-aware sticky-mod task switcher.
 *
 * Primary commit path: release the NAV layer (analogous to releasing
 * Cmd on a real Cmd+Tab). The timer and "any other key" paths are
 * backups for edge cases; in normal use, lifting your left thumb off
 * Space commits the selection immediately.
 *
 * State machine:
 *   - Idle CYC_FWD:          register mod (Cmd/Alt), tap Tab, start timer.
 *   - Idle CYC_BCK (Mac):    tap Cmd+Grave - switch windows within current app.
 *   - Idle CYC_BCK (Win):    register Alt, tap Shift+Tab, start timer.
 *   - Active CYC_FWD/BCK:    tap Tab or Shift+Tab, extend timer.
 *   - Shift held:            pause timer (list navigation).
 *   - Arrows:                keep mod held, refresh timer.
 *   - Esc:                   release + tap Esc.
 *   - NAV layer deactivates: release mod (see layer_state_set_user).
 *   - Any other key press:   release mod (backup commit path).
 *   - Timer expiry:          auto-release (see housekeeping_task_user).
 * ============================================================ */

#define CYCLOTAB_TIMEOUT_MS 1000

static bool     cyc_active     = false;
static bool     cyc_shift_held = false;
static uint16_t cyc_release_at = 0;
static uint16_t cyc_mod        = KC_NO;

/* OR with 1 so the 0 value stays a "disabled" sentinel across wrap-around. */
static void cyc_bump_timer(bool paused) {
    cyc_release_at = paused ? 0 : (timer_read() + CYCLOTAB_TIMEOUT_MS) | 1;
}

static void cyc_activate(void) {
    if (!cyc_active) {
        cyc_mod = is_mac_host() ? KC_LGUI : KC_LALT;
        register_code(cyc_mod);
        cyc_active = true;
    }
}

static void cyc_release(void) {
    if (cyc_active) {
        unregister_code(cyc_mod);
        cyc_mod        = KC_NO;
        cyc_active     = false;
        cyc_shift_held = false;
        cyc_release_at = 0;
    }
}

/* Emit Shift+Tab while cyc_mod is held - the "reverse" step in the switcher. */
static void cyc_step_back(void) {
    register_code(KC_LSFT);
    tap_code(KC_TAB);
    unregister_code(KC_LSFT);
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    /* Cyclotab active: intercept stay-active keys, release on anything else.
     * CYC_FWD/CYC_BCK are handled by the main switch below (activate/step). */
    if (cyc_active && keycode != CYC_FWD && keycode != CYC_BCK) {
        switch (keycode) {
            case KC_LSFT:
            case KC_RSFT:
                cyc_shift_held = record->event.pressed;
                cyc_bump_timer(cyc_shift_held);
                return true;
            case KC_LEFT:
            case KC_RGHT:
            case KC_UP:
            case KC_DOWN:
                cyc_bump_timer(cyc_shift_held);
                return true;
            case KC_ESC:
                if (record->event.pressed) {
                    cyc_release();
                    tap_code(KC_ESC);
                }
                return false;
            default:
                /* Commit the switch; fall through so this key still fires
                 * (e.g. K_UNDO after picking a window). */
                if (record->event.pressed) cyc_release();
                break;
        }
    }

    switch (keycode) {
        case CYC_FWD:
            if (record->event.pressed) {
                cyc_activate();
                tap_code(KC_TAB);
                cyc_bump_timer(cyc_shift_held);
            }
            return false;
        case CYC_BCK:
            if (record->event.pressed) {
                /* Idle Mac: Cmd+Grave cycles windows within the current app.
                 * Otherwise: step back inside the active switcher. */
                if (!cyc_active && is_mac_host()) {
                    register_code(KC_LGUI);
                    tap_code(KC_GRV);
                    unregister_code(KC_LGUI);
                } else {
                    cyc_activate();
                    cyc_step_back();
                    cyc_bump_timer(cyc_shift_held);
                }
            }
            return false;

        case K_UNDO:
            if (record->event.pressed) tap_primary(KC_Z);
            return false;
        case K_CUT:
            if (record->event.pressed) tap_primary(KC_X);
            return false;
        case K_COPY:
            if (record->event.pressed) tap_primary(KC_C);
            return false;
        case K_PASTE:
            if (record->event.pressed) tap_primary(KC_V);
            return false;
        case K_REDO:
            /* Mac: Cmd+Shift+Z. Windows: Ctrl+Y. */
            if (record->event.pressed) {
                if (is_mac_host()) {
                    register_code(KC_LGUI);
                    register_code(KC_LSFT);
                    tap_code(KC_Z);
                    unregister_code(KC_LSFT);
                    unregister_code(KC_LGUI);
                } else {
                    register_code(KC_LCTL);
                    tap_code(KC_Y);
                    unregister_code(KC_LCTL);
                }
            }
            return false;

        case OS_FMAC:
            if (record->event.pressed) os_override = OSO_MAC;
            return false;
        case OS_FWIN:
            if (record->event.pressed) os_override = OSO_WIN;
            return false;
        case OS_AUTO:
            if (record->event.pressed) os_override = OSO_AUTO;
            return false;

        case SH_COLN: {
            /* Shift-morphed colon combo target. Unshifted -> `:`, Shift
             * inverts -> `;`. Handles real mods, oneshot Shift, and
             * CapsWord's weak Shift. */
            if (!record->event.pressed) return false;
            const uint8_t mods    = get_mods();
            const uint8_t weak    = get_weak_mods();
            const uint8_t oneshot = get_oneshot_mods();
            if ((mods | weak | oneshot) & MOD_MASK_SHIFT) {
                unregister_mods(mods & MOD_MASK_SHIFT);
                del_weak_mods(MOD_MASK_SHIFT);
                clear_oneshot_mods();
                tap_code(KC_SCLN);
                register_mods(mods & MOD_MASK_SHIFT);
            } else {
                tap_code16(KC_COLN);
            }
            return false;
        }
    }
    return true;
}

/* Housekeeping: auto-release Cyclotab mod on timeout. */
void housekeeping_task_user(void) {
    if (cyc_release_at && timer_expired(timer_read(), cyc_release_at)) {
        cyc_release();
    }
}

/* Layer hook: releasing NAV (usually by lifting the left-home thumb off
 * Space) commits the Cyclotab selection immediately, matching the feel
 * of a real Cmd+Tab where releasing Cmd finalizes the switch. */
layer_state_t layer_state_set_user(layer_state_t state) {
    if (cyc_active && !layer_state_cmp(state, L_NAV)) {
        cyc_release();
    }
    return state;
}

/* Combos.
 *   w+f  -> `-`  (Shift -> `_`)  - corpus-safe left-top same-hand pair.
 *                                   Fires in COMBO_TERM (40ms default).
 *   ,+.  -> `:`  (Shift -> `;`)  - shift-morphed via SH_COLN. `:` is the
 *                                   unshifted glyph (Python, TS, YAML,
 *                                   C++ scope, ternary); Shift inverts
 *                                   to `;` for C-family statement
 *                                   terminators. Frees the SYM ring-top
 *                                   slot ; used to occupy. Bigram ",."
 *                                   in prose is basically unused, so
 *                                   COMBO_TERM (40ms) is safe.
 *   t+n  -> CW_TOGG              - Both-Shift-style CapsWord activation
 *                                   via the two HRM Shifts. Cross-hand
 *                                   home-row, so no motion cost. Per-combo
 *                                   term 20ms (see get_combo_term below)
 *                                   sits below normal cross-hand rolling
 *                                   speed (30-80ms) but above intentional
 *                                   two-handed chord speed (<15ms). tn is
 *                                   also a rare typed bigram - <0.05% of
 *                                   English text; cross-word "at night"
 *                                   etc. has a space between the two. */
enum combo_events {
    CB_MINUS,
    CB_COLN,
    CB_CAPS_WORD,
    COMBO_LENGTH
};
uint16_t COMBO_LEN = COMBO_LENGTH;

const uint16_t PROGMEM combo_minus_keys[]     = {KC_W, KC_F, COMBO_END};
const uint16_t PROGMEM combo_coln_keys[]      = {KC_COMM, KC_DOT, COMBO_END};
const uint16_t PROGMEM combo_caps_word_keys[] = {HR_T, HR_N, COMBO_END};

combo_t key_combos[] = {
    [CB_MINUS]     = COMBO(combo_minus_keys,     KC_MINS),
    [CB_COLN]      = COMBO(combo_coln_keys,      SH_COLN),
    [CB_CAPS_WORD] = COMBO(combo_caps_word_keys, CW_TOGG),
};

uint16_t get_combo_term(uint16_t index, combo_t *combo) {
    if (index == CB_CAPS_WORD) return 15;
    return COMBO_TERM;
}

/* CapsWord: standard letter-shifting, digits + Bspc/Del pass through.
 * KC_MINS is added to the shifted set so the w+f combo produces _ while
 * CapsWord is active - MAX_RETRY_COUNT capitalizes cleanly without the
 * combo dropping the word. */
bool caps_word_press_user(uint16_t keycode) {
    switch (keycode) {
        case KC_A ... KC_Z:
        case KC_MINS:
            add_weak_mods(MOD_BIT(KC_LSFT));
            return true;
        case KC_1 ... KC_0:
        case KC_BSPC:
        case KC_DEL:
        case KC_UNDS:
            return true;
        default:
            return false;
    }
}

