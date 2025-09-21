/**
 * Contrôle de Bandeau LED 24V avec Capteur VL6180X
 * ESP32-C3 Super Mini + MOSFET IRLZ44N
 * 
 * Fonctionnalités:
 * - Calibration automatique au premier démarrage
 * - Détection de changement de distance (±5cm)
 * - Contrôle ON/OFF du bandeau LED 24V
 * - Sauvegarde de la calibration en EEPROM
 * - Anti-rebond et gestion d'erreurs
 */

#include <Arduino.h>
#include <Wire.h>
#include <VL6180X.h>
#include <EEPROM.h>
#include "config.h"

// Objets globaux
VL6180X sensor;

// Variables globales
uint8_t referenceDistance = 0;  // Distance de référence calibrée
bool ledState = false;          // État actuel des LEDs (false = éteint)
bool systemReady = false;       // Système calibré et prêt
unsigned long lastMeasurement = 0;

// Déclaration des fonctions
void initializeSystem();
void calibrateSystem();
void handleDistanceChange(uint8_t currentDistance);
void waitForNormalPosition();
void printSystemInfo();
void printMeasurement(uint8_t distance, int difference);

void setup() {
  Serial.begin(SERIAL_BAUDRATE);
  delay(1000); // Laisser le temps au port série de s'initialiser
  
  Serial.println("==========================================================");
  Serial.println(PROJECT_NAME);
  Serial.println("Version: " FIRMWARE_VERSION);
  Serial.println("==========================================================");
  
  initializeSystem();
}

void loop() {
  if (!systemReady) {
    delay(1000);
    return;
  }
  
  // Contrôle de la fréquence de mesure
  if (millis() - lastMeasurement < MEASUREMENT_DELAY) {
    return;
  }
  lastMeasurement = millis();
  
  // Lecture de la distance
  uint8_t currentDistance = sensor.readRangeSingleMillimeters();
  
  if (sensor.timeoutOccurred()) {
    Serial.println("Erreur: Timeout du capteur");
    delay(1000);
    return;
  }
  
  // Calculer la différence absolue
  int distanceDifference = abs((int)currentDistance - (int)referenceDistance);
  
  // Affichage des informations
  printMeasurement(currentDistance, distanceDifference);
  
  // Vérifier si le changement de distance est suffisant
  if (distanceDifference >= MIN_DISTANCE_CHANGE) {
    handleDistanceChange(currentDistance);
  }
}

void initializeSystem() {
  Serial.println("Initialisation du système...");
  
  // Configuration des pins
  pinMode(LED_CONTROL_PIN, OUTPUT);
  digitalWrite(LED_CONTROL_PIN, LOW); // LEDs éteintes par défaut
  Serial.println("✓ GPIO configurés");
  
  // Initialisation I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("✓ I2C initialisé (SDA: GPIO" + String(SDA_PIN) + ", SCL: GPIO" + String(SCL_PIN) + ")");
  
  // Initialisation du capteur
  sensor.init();
  sensor.configureDefault();
  sensor.setTimeout(500);
  Serial.println("✓ Capteur VL6180X initialisé");
  
  // Initialisation EEPROM
  EEPROM.begin(EEPROM_SIZE);
  Serial.println("✓ EEPROM initialisé");
  
  // Vérifier s'il y a une calibration sauvegardée
  uint8_t savedDistance = EEPROM.read(EEPROM_ADDRESS);
  
  if (savedDistance != 255 && savedDistance > 0 && savedDistance < 200) {
    Serial.println("\n📏 Distance de référence trouvée en mémoire: " + String(savedDistance) + " mm");
    Serial.println("Appuyez sur 'r' dans les 5 secondes pour recalibrer...");
    Serial.println("Ou appuyez sur une autre touche pour continuer...");
    
    unsigned long startTime = millis();
    bool recalibrate = false;
    
    while (millis() - startTime < 5000) {
      if (Serial.available()) {
        char input = Serial.read();
        if (input == 'r' || input == 'R') {
          recalibrate = true;
          Serial.println("Recalibration demandée !");
          break;
        } else {
          Serial.println("Utilisation de la calibration existante.");
          break;
        }
      }
    }
    
    if (!recalibrate) {
      referenceDistance = savedDistance;
      systemReady = true;
    }
  }
  
  if (!systemReady) {
    calibrateSystem();
  }
  
  printSystemInfo();
}

void calibrateSystem() {
  Serial.println("\n🎯 *** CALIBRATION DU SYSTÈME ***");
  Serial.println("Positionnez le capteur dans sa position normale.");
  Serial.println("Assurez-vous qu'aucun objet ne gêne le capteur.");
  
  for (int i = CALIBRATION_DELAY / 1000; i > 0; i--) {
    Serial.println("Calibration dans " + String(i) + " seconde(s)...");
    delay(1000);
  }
  
  Serial.println("\n📊 Calibration en cours...");
  
  long totalDistance = 0;
  int validSamples = 0;
  
  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
    uint8_t distance = sensor.readRangeSingleMillimeters();
    
    if (!sensor.timeoutOccurred() && distance > 0 && distance < 200) {
      totalDistance += distance;
      validSamples++;
      Serial.println("  Échantillon " + String(i + 1) + "/" + String(CALIBRATION_SAMPLES) + ": " + String(distance) + " mm ✓");
    } else {
      Serial.println("  Échantillon " + String(i + 1) + "/" + String(CALIBRATION_SAMPLES) + ": Erreur ✗");
      i--; // Reprendre cet échantillon
    }
    
    delay(200);
  }
  
  if (validSamples >= CALIBRATION_SAMPLES / 2) { // Au moins 50% d'échantillons valides
    referenceDistance = totalDistance / validSamples;
    
    // Sauvegarder en EEPROM
    EEPROM.write(EEPROM_ADDRESS, referenceDistance);
    EEPROM.commit();
    
    systemReady = true;
    
    Serial.println("\n✅ *** CALIBRATION TERMINÉE ***");
    Serial.println("Distance de référence: " + String(referenceDistance) + " mm");
    Serial.println("Calibration sauvegardée en mémoire.");
  } else {
    Serial.println("\n❌ *** ERREUR DE CALIBRATION ***");
    Serial.println("Nombre d'échantillons valides insuffisant: " + String(validSamples) + "/" + String(CALIBRATION_SAMPLES));
    Serial.println("Vérifiez le capteur et redémarrez le système.");
    
    // Boucle infinie avec indication d'erreur
    while (true) {
      digitalWrite(LED_CONTROL_PIN, HIGH);
      delay(200);
      digitalWrite(LED_CONTROL_PIN, LOW);
      delay(200);
    }
  }
}

void handleDistanceChange(uint8_t currentDistance) {
  // Basculer l'état des LEDs
  ledState = !ledState;
  digitalWrite(LED_CONTROL_PIN, ledState ? HIGH : LOW);
  
  Serial.println("\n🔄 *** CHANGEMENT DÉTECTÉ ***");
  Serial.println("Distance détectée: " + String(currentDistance) + " mm");
  Serial.println("💡 LEDs " + String(ledState ? "ALLUMÉES 🟢" : "ÉTEINTES 🔴"));
  
  // Délai anti-rebond
  Serial.println("Délai anti-rebond...");
  delay(DEBOUNCE_DELAY);
  
  // Attendre le retour à la distance normale
  Serial.println("En attente du retour à la position normale...");
  waitForNormalPosition();
  
  Serial.println("✅ Position normale restaurée.");
  Serial.println("----------------------------------------------------------");
}

void waitForNormalPosition() {
  unsigned long startTime = millis();
  const unsigned long timeout = 30000; // 30 secondes timeout
  
  while (millis() - startTime < timeout) {
    uint8_t checkDistance = sensor.readRangeSingleMillimeters();
    
    if (!sensor.timeoutOccurred()) {
      int checkDiff = abs((int)checkDistance - (int)referenceDistance);
      if (checkDiff < MIN_DISTANCE_CHANGE) {
        return; // Position normale atteinte
      }
    }
    
    // Indication visuelle d'attente (clignotement lent)
    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 1000) {
      lastBlink = millis();
      Serial.print(".");
    }
    
    delay(100);
  }
  
  Serial.println("\n⚠️ Timeout: retour à la position normale non détecté");
}

void printSystemInfo() {
  Serial.println("\n🚀 *** SYSTÈME PRÊT ***");
  Serial.println("Distance de référence: " + String(referenceDistance) + " mm");
  Serial.println("Seuil de détection: ±" + String(MIN_DISTANCE_CHANGE) + " mm");
  Serial.println("État initial des LEDs: ÉTEINTES 🔴");
  Serial.println("Pin de contrôle: GPIO" + String(LED_CONTROL_PIN));
  Serial.println("==========================================================");
  Serial.println("Approchez votre main du capteur pour tester le système !");
  Serial.println("==========================================================\n");
}

void printMeasurement(uint8_t distance, int difference) {
  static unsigned long lastPrint = 0;
  
  // Afficher les mesures toutes les 2 secondes pour éviter le spam
  if (millis() - lastPrint > 2000) {
    lastPrint = millis();
    
    Serial.print("📏 Distance: ");
    Serial.print(distance);
    Serial.print(" mm | Référence: ");
    Serial.print(referenceDistance);
    Serial.print(" mm | Écart: ");
    Serial.print(difference);
    Serial.print(" mm | LEDs: ");
    Serial.print(ledState ? "ON 🟢" : "OFF 🔴");
    
    // Indicateur de proximité
    if (difference >= MIN_DISTANCE_CHANGE * 0.8) {
      Serial.print(" ⚠️ PROCHE");
    }
    
    Serial.println();
  }
}