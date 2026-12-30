// Values you may want to change. Limits that protect hardware say so.
#pragma once

// --- Speakers ---------------------------------------------------------------
// Lowest impedance connected, in ohms. The power limit is worked out from this.
// Setting it HIGHER than the real speaker lets too much power through.
#ifndef SPEAKER_OHMS
#define SPEAKER_OHMS            4.0f
#endif

// --- Power (protects the board) ---------------------------------------------
#define AMP_CONTINUOUS_W        16.0f  // per channel over seconds, heat limit at 40 C ambient [calculated]
#define EFUSE_MIN_A             4.3f   // lowest the eFuse may trip at with R42 = 680 ohm (4.9 A typical)
#define AMP_EFFICIENCY          0.85f
#define CHARGER_USE             0.90f  // use at most this share of what the charger offers
#define RAIL_5V_RESERVE_W       4.5f   // LEDs, MCU and losses
#define NO_CONTRACT_W           20.0f  // assumed input power if the charger contract is unknown

#define V20_ON_MV               18500  // amps may start above this
#define V20_OFF_MV              17000  // amps stop below this
#define V20_MAX_MV              21800

// Volume is reduced from TEMP_START_C and reaches a quarter of the power at TEMP_END_C
#define TEMP_START_C            95.0f
#define TEMP_END_C              120.0f

// --- LEDs (protects the board) ----------------------------------------------
#define LED_MAX_MA              400    // all 36 LEDs together. Full white would be 1300 mA
#define LED_MA_PER_COLOUR       12
#define BOARD_MA                250    // everything on the 5 V rail except LED light [estimate]

// --- Audio ------------------------------------------------------------------
#define START_VOLUME_DB         (-20)
#define MIN_VOLUME_DB           (-60)
