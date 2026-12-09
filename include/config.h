#ifndef CONFIG_H
#define CONFIG_H

// =========================================================================
// SERVO MOTOR PINS & ANGLES (3x MG996R)
// =========================================================================
#define PIN_SERVO_DIVERTER    13  // Servo 1: Primary chute diverter (MG996R)
#define PIN_SERVO_TRAPDOOR    14  // Servo 2: Drop-door trapdoor (MG996R)
#define PIN_SERVO_DIVERTER_2  32  // Servo 3: Secondary / wet-reject diverter (NEW)

// Primary diverter angles mapped to each recycling compartment
#define ANGLE_PAPER           90  // Paper compartment (Blue)
#define ANGLE_GLASS           45  // Glass compartment (Brown)
#define ANGLE_PLASTIC         0   // Plastic / Aluminium Can compartment (Orange)

// Trapdoor positions
#define ANGLE_TRAP_OPEN       90  // Open trapdoor to drop sorted item
#define ANGLE_TRAP_CLOSE      0   // Closed/locked trapdoor (default idle state)

// Secondary diverter angles (NEW — calibrate to physical wet-reject chute)
#define ANGLE_DIVERTER2_IDLE  90  // Neutral idle position
#define ANGLE_DIVERTER2_LEFT  45  // Wet-reject chute
#define ANGLE_DIVERTER2_RIGHT 135 // Clean recycling path

// =========================================================================
// BUZZER FEEDBACK 
// =========================================================================
#define PIN_BUZZER            4   // Active/passive buzzer GPIO
#define BUZZ_OK_MS            150 // Short confirmation beep (ms)
#define BUZZ_REJECT_MS        600 // Long wet-reject warning beep (ms)

// =========================================================================
// OLED DISPLAY PINS (0.91" I2C — 128x32)
// =========================================================================
#define PIN_OLED_SDA          21  // I2C Data line
#define PIN_OLED_SCL          22  // I2C Clock line

// =========================================================================
// ULTRASONIC SENSOR PINS (3x HC-SR04)
// Note: Echo pins use 1k/2k ohm voltage dividers to step 5V down to 3.3V
// =========================================================================
#define PIN_US_PAPER_TRIG     25  // Paper bin Trigger pin (Output)
#define PIN_US_PAPER_ECHO     35  // Paper bin Echo pin (Input-only GPIO)

#define PIN_US_GLASS_TRIG     26  // Glass bin Trigger pin (Output)
#define PIN_US_GLASS_ECHO     36  // Glass bin Echo pin (Input-only GPIO)

#define PIN_US_PLASTIC_TRIG   33  // Plastic/Can bin Trigger pin (Output)
#define PIN_US_PLASTIC_ECHO   39  // Plastic/Can bin Echo pin (Input-only GPIO)

// =========================================================================
// AUXILIARY SENSOR PINS
// =========================================================================
#define PIN_LDR               34  // Light Dependent Resistor (ADC1 — Wi-Fi safe)
#define PIN_PROX              27  // Inductive Proximity Sensor (Metal detection)
#define PIN_HX711_DT          18  // HX711 Load Cell Data pin
#define PIN_HX711_SCK         19  // HX711 Load Cell Clock pin
#define PIN_DOOR_SW           23  // Service door limit switch (Pauses system when open)

// =========================================================================
// ESP32-CAM SERIAL INTERFACE — UART2 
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
#define ITEM_MAX_MASS_G       1000.0f // Single-item 1kg load cell overload limit (g) (NEW)
#define LDR_ITEM_THRESHOLD    3800    // Optical LDR trigger threshold (blocked/dark > ambient) (NEW)

#endif // CONFIG_H