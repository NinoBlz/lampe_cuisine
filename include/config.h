#ifndef CONFIG_H
#define CONFIG_H

// Configuration des pins
#ifndef LED_CONTROL_PIN
#define LED_CONTROL_PIN 10      // GPIO10 pour contrôler le MOSFET
#endif

#ifndef SDA_PIN
#define SDA_PIN 8              // GPIO8 pour I2C SDA
#endif

#ifndef SCL_PIN
#define SCL_PIN 9              // GPIO9 pour I2C SCL
#endif

// Paramètres du système
#define MIN_DISTANCE_CHANGE 50  // 5cm en millimètres
#define CALIBRATION_SAMPLES 10  // Nombre d'échantillons pour calibration
#define MEASUREMENT_DELAY 200   // Délai entre mesures (ms)
#define DEBOUNCE_DELAY 500     // Délai anti-rebond (ms)
#define CALIBRATION_DELAY 3000  // Délai avant calibration (ms)

// Configuration EEPROM
#define EEPROM_SIZE 512
#define EEPROM_ADDRESS 0       // Adresse pour sauvegarder la référence

// Configuration série
#define SERIAL_BAUDRATE 115200

// Version du firmware
#define FIRMWARE_VERSION "1.0.0"
#define PROJECT_NAME "LED Control VL6180X"

#endif // CONFIG_H