#ifndef CONFIG_H
#define CONFIG_H

// =========================================================================
// SERVO MOTOR PINS & ANGLES (3x MG996R — PCB Headers H1, H2, H3)
// =========================================================================
#define PIN_SERVO_DIVERTER    4   // H1 (SERVO_1): Primary chute diverter (MG996R)
#define PIN_SERVO_TRAPDOOR    5   // H2 (SERVO_2): Drop-door trapdoor (MG996R)
#define PIN_SERVO_DIVERTER_2  18  // H3 (SERVO_3): Secondary / wet-reject diverter

// Primary diverter angles mapped to each recycling compartment
#define ANGLE_PAPER           90  // Paper compartment (Blue)
#define ANGLE_GLASS           45  // Glass compartment (Brown)
#define ANGLE_PLASTIC         0   // Plastic / Aluminium Can compartment (Orange)

// Trapdoor positions
#define ANGLE_TRAP_OPEN       90  // Open trapdoor to drop sorted item
#define ANGLE_TRAP_CLOSE      0   // Closed/locked trapdoor (default idle state)

// Secondary diverter angles (calibrate to physical wet-reject chute)
#define ANGLE_DIVERTER2_IDLE  90  // Neutral idle position
#define ANGLE_DIVERTER2_LEFT  45  // Wet-reject chute
#define ANGLE_DIVERTER2_RIGHT 135 // Clean recycling path

// =========================================================================
// BUZZER FEEDBACK (Repurposed PCB Terminal J4: GPIO 19 + GND)
// =========================================================================
#define PIN_BUZZER            19  // J4 (silkscreen BTN_PAPER): Active/passive buzzer GPIO
#define BUZZ_OK_MS            150 // Short confirmation beep (ms)
#define BUZZ_REJECT_MS        600 // Long wet-reject warning beep (ms)

// =========================================================================
// OLED DISPLAY PINS (0.91" I2C — 128x32, PCB Header H8)
// =========================================================================
#define PIN_OLED_SDA          21  // H8 Pin 4: I2C Data line
#define PIN_OLED_SCL          22  // H8 Pin 3: I2C Clock line

// =========================================================================
// ULTRASONIC SENSOR PINS (3x HC-SR04 — PCB Headers H4, H5, H6)
// Note: PCB has 2k ohm series resistors (R1-R3) on ECHO lines
// =========================================================================
#define PIN_US_PAPER_TRIG     26  // H4 (US_1) Trigger pin (Output)
#define PIN_US_PAPER_ECHO     35  // H4 (US_1) Echo pin via R1 (Input-only GPIO)

#define PIN_US_GLASS_TRIG     25  // H5 (US_2) Trigger pin (Output)
#define PIN_US_GLASS_ECHO     34  // H5 (US_2) Echo pin via R2 (Input-only GPIO)

#define PIN_US_PLASTIC_TRIG   33  // H6 (US_3) Trigger pin (Output)
#define PIN_US_PLASTIC_ECHO   39  // H6 (US_3) Echo pin via R3 (Input-only GPIO)

// =========================================================================
// AUXILIARY SENSOR & SAFETY INTERLOCK PINS
// =========================================================================
#define PIN_LDR               15  // H9 (LDR_MOD): ADC2 pin — use Digital DO mode when Wi-Fi is active
#define PIN_PROX              32  // J7 (M12_INDUCTIVE): NPN Inductive Proximity Sensor (INPUT_PULLUP)
#define PIN_HX711_DT          14  // H7 (HX711): Load Cell Data pin
#define PIN_HX711_SCK         27  // H7 (HX711): Load Cell Clock pin
#define PIN_DOOR_SW           23  // J5 (silkscreen BTN_GLASS): Service door limit switch (INPUT_PULLUP)
#define PIN_SPARE_J6          13  // J6 (silkscreen BTN_PLASTIC): Unused spare 2-pin terminal (GPIO 13 + GND)

// =========================================================================
// ESP32-CAM SERIAL INTERFACE — UART2 (PCB U2)
// =========================================================================
#define PIN_CAM_RX            16  // ESP32 RX2 <- ESP32-CAM U0T (TX)
#define PIN_CAM_TX            17  // ESP32 TX2 -> ESP32-CAM U0R (RX)
#define CAM_BAUD_RATE         115200

// =========================================================================
// BIN CALIBRATION & ALERT THRESHOLDS
// =========================================================================
#define BIN_HEIGHT_CM         30.0f   // Measured distance (cm) from sensor to empty bin floor
#define BIN_SENSOR_OFFSET_CM  0.0f    // Optional mounting offset (cm) applied to raw readings
#define BIN_FULL_PERCENT      85      // Volume percentage threshold to trigger "Bin Full" alert
#define BIN_MAX_MASS_KG       5.0f    // Cumulative bin mass limit (kg) for "Bin Full" alert
#define ITEM_MAX_MASS_G       1000.0f // Single-item 1kg load cell overload limit (g)
#define LDR_ITEM_THRESHOLD    3800    // Legacy analog threshold (use LDR_ACTIVE_STATE on GPIO 15)
#define LDR_ACTIVE_STATE      HIGH    // Digital DO trigger state when item blocks LDR (flip to LOW if inverted)

#endif // CONFIG_H