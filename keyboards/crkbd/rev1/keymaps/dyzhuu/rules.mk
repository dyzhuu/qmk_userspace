CONVERT_TO                   = promicro_rp2040

# Split serial: force the RP2040 PIO driver, not bit-bang.
SERIAL_DRIVER                = vendor

# Kill RGB. crkbd/rev1/keyboard.json defaults rgblight to on; the effect
# loop competes with split-serial polling on RP2040 and causes visible
# lag / dropped keys during fast typing on whichever half is master.
RGBLIGHT_ENABLE              = no

# Eager-on-press debounce: fire press events immediately (0ms), debounce
# only releases. Trades slightly noisier release detection for near-zero
# press latency vs the default sym_defer_g's 5ms wait on every event.
DEBOUNCE_TYPE                = asym_eager_defer_pk

# NKRO so fast rolls / chorded modifier combos don't get truncated at the
# 6-key USB HID boot-protocol limit. Default (FORCE_NKRO in config.h)
# picks NKRO at boot instead of leaving it EEPROM-toggled.
NKRO_ENABLE                  = yes

# Runtime OS detection - single firmware, works on Mac + Windows. Replaces
# the compile-time OS_MAC / OS_WIN split.
OS_DETECTION_ENABLE          = yes

COMBO_ENABLE                 = yes
REPEAT_KEY_ENABLE            = yes
LAYER_LOCK_ENABLE            = yes
CAPS_WORD_ENABLE             = yes
