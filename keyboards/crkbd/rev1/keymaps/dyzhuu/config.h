/*
Copyright 2012 Jun Wako <wakojun@gmail.com>
Copyright 2015 Jack Humbert

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

/* Timeless home-row mods - native QMK port of urob's ZMK design
 * (Getreuer's canonical five-line stack).
 *   TAPPING_TERM 250 - generous, "timer-insensitive"
 *   Permissive Hold  = balanced flavor (press+release inside term = hold)
 *   Flow Tap         = require-prior-idle-ms (streak-typing forces taps)
 *   Chordal Hold     = positional-hold-tap (same-hand rolls resolve as tap)
 *   Speculative Hold = hold-while-undecided (instant mod for mouse chords)
 * Thumbs are excluded from Chordal Hold by default. */
#define TAPPING_TERM 250
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD
#define FLOW_TAP_TERM 150
#define CHORDAL_HOLD
#define SPECULATIVE_HOLD

/* Backspace shares the Num layer hold (LT(NUM, BSPC)). QUICK_TAP_TERM
 * enables the "double-tap-and-hold" recovery for auto-repeat delete
 * (tap Bspc, then tap-and-hold within this window -> repeat-delete). */
#define QUICK_TAP_TERM 120

/* Combos - tight, so rolls don't misfire. Per-combo overrides live in
 * get_combo_term (keymap.c) - CapsWord (t+n) uses a much tighter term.
 * 30ms sits above intentional-chord speed (<20ms) but low enough that
 * the tap-output latency on solo w/f/,/. presses stays imperceptible. */
#define COMBO_TERM 30
#define COMBO_TERM_PER_COMBO

/* Auto-cancel CapsWord if idle. Default is 5000ms; 3s is tight enough that
 * a stuck CapsWord after a distraction resolves before you notice it, but
 * long enough for a normal mid-word pause (backspace, glance at screen). */
#define CAPS_WORD_IDLE_TIMEOUT 3000

/* Default the report protocol to NKRO instead of leaving it EEPROM-toggled.
 * Ensures fast chords / rolls aren't capped at the 6-key HID boot-protocol
 * limit on any boot. NKRO_ENABLE in rules.mk compiles support in. */
#define FORCE_NKRO

/* Split identity without EEPROM handedness.
 *
 * Right half's USB is dead, so USB always goes into the left half.
 * With that fixed, SPLIT_USB_DETECT + MASTER_LEFT (QMK default) is
 * sufficient: the half with USB is master and knows it's the left,
 * the slave deduces it's the right. Same firmware on both halves,
 * plain `qmk flash` twice - no -t uf2-split-left/right dance, no
 * EEPROM byte to disagree with the firmware.
 *
 * Tradeoff: plugging USB into the right half would mirror the keys
 * (right thinks it's left). Not a concern given the hardware situation. */
#define SPLIT_USB_DETECT
