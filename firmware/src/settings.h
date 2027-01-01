// Values you may want to change. Limits that protect hardware say so.
#pragma once

// --- Speakers ---------------------------------------------------------------
// Lowest impedance connected, in ohms. The power limit is worked out from this.
// Setting it HIGHER than the real speaker lets too much power through.
#ifndef SPEAKER_OHMS
#define SPEAKER_OHMS            4.0f
#endif

// --- Power (protects the board) ---------------------------------------------
#define AMP_CONTINUOUS_W        16.0f  // per channel over seconds. Nonstop, heat lowers it to about 10 W into 4 ohm [calculated]
#define EFUSE_MIN_A             4.3f   // lowest the eFuse may trip at with R42 = 680 ohm (4.9 A typical)
#define AMP_EFFICIENCY          0.85f
#define CHARGER_USE             0.90f  // use at most this share of what the charger offers
#define RAIL_5V_RESERVE_W       4.5f   // board LEDs, MCU and losses. The LED strip is added to this
#define BUCK_EFFICIENCY         0.88f  // of the 5 V converter [estimate]
#define ISNS_LOST_W             10.0f  // speaker power left if the amp current reading is clearly wrong
#define NO_CONTRACT_W           20.0f  // assumed input power if the charger contract is unknown

#define V20_ON_MV               18000  // amps may start above this. A 20 V charger may give 19 V, which can read as 18.4
#define V20_OFF_MV              17000  // amps stop below this
#define V20_MAX_MV              21800

// Volume is reduced from TEMP_START_C and reaches a quarter of the power at TEMP_END_C
#define TEMP_START_C            95.0f
#define TEMP_END_C              120.0f

// --- LEDs (protects the board) ----------------------------------------------
#define LED_MAX_MA              400    // all 36 LEDs together. Full white would be 1300 mA
#define LED_MA_PER_COLOUR       12
#define BOARD_MA                250    // everything on the 5 V rail except LED light [estimate]

// --- LED strip on J18 (protects the board: these pads have no fuse) ----------
#define STRIP_LEDS              60     // LEDs on your strip, 0 if there is none
#define STRIP_LEDS_MAX          300
#define STRIP_MAX_MA            1500   // for the whole strip. The 5 V converter gives 3000 in all
#define STRIP_MA_PER_COLOUR     20     // older WS2812B. Newer ones draw less
#define STRIP_IDLE_MA           1      // each LED, even when dark
// The strip is dimmed from STRIP_HOT_C and dark at STRIP_OFF_C, measured beside the converter
#define STRIP_HOT_C             75.0f
#define STRIP_OFF_C             95.0f

// --- Audio ------------------------------------------------------------------
#define START_VOLUME_DB         (-20)
#define MIN_VOLUME_DB           (-60)
#define BUTTON_STEP_DB          2      // only without a computer. With one, the computer decides
