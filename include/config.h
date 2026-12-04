#ifndef CONFIG_H
#define CONFIG_H

// =========================================================================
// SERVO MOTOR PINS & ANGLES
// =========================================================================
#define PIN_SERVO_DIVERTER 13  // GPIO pin for the chute diverter servo (MG996R)
#define PIN_SERVO_TRAPDOOR 14  // GPIO pin for the drop-door trapdoor servo (MG996R)

// Diverter angles mapped to each recycling compartment (per operational flowchart)
#define ANGLE_PAPER      90    // Paper compartment (Blue)
#define ANGLE_GLASS      45    // Glass compartment (Brown)
#define ANGLE_PLASTIC    0     // Plastic / Aluminium Can compartment (Orange)

// Trapdoor positions
#define ANGLE_TRAP_OPEN  90    // Open trapdoor to drop sorted item
#define ANGLE_TRAP_CLOSE 0     // Closed/locked trapdoor (default idle state)

// =========================================================================
// OLED DISPLAY PINS (I2C)
// =========================================================================
#define PIN_OLED_SDA 21        // I2C Data line
#define PIN_OLED_SCL 22        // I2C Clock line

// =========================================================================
// ULTRASONIC SENSOR PINS (3x HC-SR04)
// Note: Echo pins use 1k/2k ohm voltage dividers to step 5V down to 3.3V
// =========================================================================
#define PIN_US_PAPER_TRIG   25 // Paper bin Trigger pin (Output)
#define PIN_US_PAPER_ECHO   35 // Paper bin Echo pin (Input-only GPIO)

#define PIN_US_GLASS_TRIG   26 // Glass bin Trigger pin (Output)
#define PIN_US_GLASS_ECHO   36 // Glass bin Echo pin (Input-only GPIO)

#define PIN_US_PLASTIC_TRIG 33 // Plastic/Can bin Trigger pin (Output)
#define PIN_US_PLASTIC_ECHO 39 // Plastic/Can bin Echo pin (Input-only GPIO)

// =========================================================================
// AUXILIARY SENSOR PINS
// =========================================================================
#define PIN_LDR        34      // Light Dependent Resistor (Analog input)
#define PIN_PROX       27      // Inductive Proximity Sensor (Metal detection)
#define PIN_HX711_DT   18      // HX711 Load Cell Data pin
#define PIN_HX711_SCK  19      // HX711 Load Cell Clock pin
#define PIN_DOOR_SW    23      // Service door limit switch (Pauses system when open)

// =========================================================================
// BIN CALIBRATION & ALERT THRESHOLDS
// =========================================================================
#define BIN_HEIGHT_CM        30.0  // Measured distance (cm) from sensor to empty bin floor
#define BIN_SENSOR_OFFSET_CM 0.0f  // Optional mounting offset (cm) applied to raw readings
#define BIN_FULL_PERCENT     85    // Volume percentage threshold to trigger "Bin Full" alert
#define BIN_MAX_MASS_KG      5.0   // Cumulative mass limit (kg) to trigger "Bin Full" alert

#endif