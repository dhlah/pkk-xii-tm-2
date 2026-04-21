/********* PLANT WATERING SYSTEM – PRO MAX STABLE *********/

#define BLYNK_TEMPLATE_ID "TMPL6AlVE30im"
#define BLYNK_TEMPLATE_NAME "Smart garden"
#define BLYNK_AUTH_TOKEN "ZK7K6kUIIlFOqNACa2puvF_JZZl-meNp"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

#define BLYNK_PRINT Serial

LiquidCrystal_I2C lcd(0x27, 16, 2);

char ssid[] = "55";
char pass[] = "66666666";

#define sensor A0
#define waterPump D3

BlynkTimer timer;

/* SYSTEM */
uint8_t moistureThreshold = 50;  // Lowered from 80 for more responsive watering
unsigned long pumpStart = 0;
unsigned long pumpLimit = 7000;
bool pumpState = false;
bool autoMode = true;

/* SMART WATERING */
unsigned long lastWatering = 0;
unsigned long restTime = 5000;  // Reduced from 15000 for testing (5 sec between cycles)
uint8_t maxWatering = 3;
uint8_t wateringCount = 0;

/* PRO MAX */
bool manualActive = false;
unsigned long lastManual = 0;
unsigned long manualTimeout = 60000;

uint8_t dryCount = 0;
uint8_t dryThreshold = 3;  // Reduced from 5 - trigger after 6 seconds (3 * 2sec) instead of 10sec

/* FIRST RUN FLAG */
bool isFirstRun = true;


/* ANTI LOOP */
bool fromSystem = false;

/* LCD OPTIMIZATION */
bool lcdNeedsUpdate = true;
uint8_t lastMoisture = 255;
bool lastMoistureWet = true;
bool lastAutoMode = true;
bool lastPumpState = false;
uint8_t lastWateringCount = 0;
bool lastWiFiStatus = false;
unsigned long lastWiFiAttempt = 0;
unsigned long wifiRetryInterval = 5000;
unsigned long lastBlynkCheck = 0;
unsigned long blynkCheckInterval = 500;

/* FUNCTION DECLARATIONS */
void soilMoistureSensor();
void pumpProtection();
void pumpOn();
void pumpOff();
void logEvent(const char* eventType, const char* message);

/* LOGGING HELPER */
void logEvent(const char* eventType, const char* message) {
  Serial.print("[" );
  Serial.print(millis() / 1000);
  Serial.print("s] ");
  Serial.print(eventType);
  Serial.print(": ");
  Serial.println(message);
}

/* ================================ */
void setup() {
  Wire.begin(4, 5);
  lcd.init();
  lcd.backlight();
  lcd.clear();

  Serial.begin(9600);
  delay(100);
  Serial.println();
  Serial.println("\n=== SMART GARDEN SYSTEM STARTING ===");
  logEvent("INIT", "Initializing hardware...");

  lcd.setCursor(0, 0);
  lcd.print("SMART GARDEN");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(2000);
  lcd.clear();

  pinMode(waterPump, OUTPUT);
  digitalWrite(waterPump, HIGH);

  WiFi.begin(ssid, pass);
  Blynk.config(BLYNK_AUTH_TOKEN);

  unsigned long startAttempt = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000) {
    delay(500);
  }

  lcd.clear();

  if (WiFi.status() == WL_CONNECTED) {
    lcd.print("WiFi OK");
    logEvent("WIFI", "Connected!");
  } else {
    lcd.print("WiFi FAIL");
    logEvent("WIFI", "Connection timeout!");
  }

  Blynk.connect(5000);

  delay(1500);
  lcd.clear();

  if (Blynk.connected()) {
    logEvent("BLYNK", "Connected!");
    
    // Sync virtual pins from Blynk
    logEvent("INIT", "Syncing configurations from Blynk...");
    Blynk.syncVirtual(V2, V3, V4);
    delay(200);
    
    // Update UI with current state
    Blynk.virtualWrite(V5, autoMode ? (manualActive ? "MANUAL" : "AUTO") : "OFF");
    lastBlynkCheck = millis();
    
    Serial.print("[INIT] Configs synced - Mode: AUTO, Threshold: ");
    Serial.print((int)moistureThreshold);
    Serial.print(", MaxWater: ");
    Serial.println((int)maxWatering);
  } else {
    logEvent("BLYNK", "Connection failed - using default settings");
  }

  timer.setInterval(2000L, soilMoistureSensor);
  timer.setInterval(500L, pumpProtection);
  
  // Initialize lastWatering to allow watering on startup
  lastWatering = millis();
  dryCount = 0;  // Reset to allow quick start
  
  logEvent("INIT", "System ready!");
  Serial.println("===================================\n");
}

/* ====================================== */
// MANUAL CONTROL
BLYNK_WRITE(V1) {
  if (fromSystem) return;

  manualActive = true;
  lastManual = millis();
  lcdNeedsUpdate = true;

  if (param.asInt()) {
    pumpOn();
    logEvent("MANUAL", "Pump turned ON");
  } else {
    pumpOff();
    logEvent("MANUAL", "Pump turned OFF");
  }

  if (Blynk.connected()) {
    Blynk.virtualWrite(V5, "MANUAL");
    lastBlynkCheck = millis();
  }
}

BLYNK_WRITE(V2) {
  autoMode = param.asInt();
  lcdNeedsUpdate = true;
  if (autoMode) {
    logEvent("MODE", "AUTO mode enabled");
  } else {
    logEvent("MODE", "AUTO mode disabled");
  }
}

BLYNK_WRITE(V3) {
  moistureThreshold = param.asInt();
  Serial.print("[CONFIG] Moisture threshold changed to: ");
  Serial.println(moistureThreshold);
}

BLYNK_WRITE(V4) {
  maxWatering = param.asInt();
  lcdNeedsUpdate = true;
  Serial.print("[CONFIG] Max watering cycles changed to: ");
  Serial.println(maxWatering);
}

// Virtual pin sync confirmation
BLYNK_CONNECTED() {
  if (Blynk.connected()) {
    Blynk.syncVirtual(V2, V3, V4);
  }
}

/* ====================================== */
void soilMoistureSensor() {
  int value = analogRead(sensor);
  uint8_t moisture = constrain(map(value, 1023, 300, 0, 100), 0, 100);
  static unsigned long lastLog = 0;
  static unsigned long lastDebug = 0;
  
  if (millis() - lastLog > 10000) {
    Serial.print("[SENSOR] Moisture: ");
    Serial.print(moisture);
    Serial.print("% | DryCount: ");
    Serial.print((int)dryCount);
    Serial.print(" | Mode: ");
    Serial.println(autoMode ? (manualActive ? "MANUAL" : "AUTO") : "OFF");
    lastLog = millis();
  }
  
  // Debug 8auto watering conditions every  seconds
  if (millis() - lastDebug > 8000 && autoMode) {
    unsigned long currentTime = millis();
    Serial.print("[AUTO_DEBUG] autoMode=");
    Serial.print(autoMode ? "T" : "F");
    Serial.print(" manual=");
    Serial.print(manualActive ? "T" : "F");
    Serial.print(" dryCount=");
    Serial.print((int)dryCount);
    Serial.print(" threshold=");
    Serial.print((int)dryThreshold);
    Serial.print(" pumpState=");
    Serial.print(pumpState ? "T" : "F");
    Serial.print(" timeDiff=");
    Serial.print(currentTime - lastWatering);
    Serial.print("/");
    Serial.print(restTime);
    Serial.print(" waterCount=");
    Serial.print((int)wateringCount);
    Serial.print("/");
    Serial.println((int)maxWatering);
    lastDebug = millis();
  }

  bool blynkReady = (millis() - lastBlynkCheck >= blynkCheckInterval) && Blynk.connected();
  
  // Send to Blynk if changed
  if (moisture != lastMoisture && blynkReady) {
    Blynk.virtualWrite(V0, moisture);
    lastMoisture = moisture;
    lcdNeedsUpdate = true;
  }

  // RESET watering count when soil is significantly wet
  if (moisture > moistureThreshold + 5) {
    if (wateringCount > 0 || dryCount > 0) {
      logEvent("CYCLE", "Soil wet - watering cycle reset");
      wateringCount = 0;
      dryCount = 0;
      lcdNeedsUpdate = true;
    }
  }

  // Check manual mode timeout
  unsigned long currentTime = millis();
  if (manualActive && (currentTime - lastManual > manualTimeout)) {
    manualActive = false;
    lcdNeedsUpdate = true;
    logEvent("MODE", "Manual mode timeout - back to AUTO");
    if (blynkReady) {
      Blynk.virtualWrite(V5, "AUTO");
      lastBlynkCheck = currentTime;
    }
  }

  // Detect dry soil
  if (moisture < moistureThreshold) {
    if (dryCount < 255) dryCount++;
  } else {
    dryCount = 0;
  }

  // Auto watering logic
  if (!autoMode) {
    if (pumpState) pumpOff();
  } else {
    // First run: trigger if moisture is below threshold regardless of dryCount
    if (isFirstRun && moisture < moistureThreshold && !pumpState && wateringCount < maxWatering) {
      pumpOn();
      isFirstRun = false;
      logEvent("AUTO", "First run - pump triggered");
    }
    // Normal operation: wait for dryCount threshold
    else if (!isFirstRun && !manualActive && dryCount >= dryThreshold && !pumpState &&
        (currentTime - lastWatering > restTime) && wateringCount < maxWatering) {
      pumpOn();
      dryCount = 0;
    }
  }

  // Update LCD only when needed (dirty flag)
  bool moistureChanged = (moisture != lastMoisture);
  bool wetStatusChanged = ((moisture < moistureThreshold) != lastMoistureWet);
  bool autoModeChanged = (autoMode != lastAutoMode);
  bool pumpChanged = (pumpState != lastPumpState);
  bool wateringChanged = (wateringCount != lastWateringCount);
  bool wifiStatusChanged = ((WiFi.status() == WL_CONNECTED) != lastWiFiStatus);

  if (lcdNeedsUpdate || moistureChanged || wetStatusChanged || autoModeChanged || 
      pumpChanged || wateringChanged || wifiStatusChanged) {
    
    // Update only changed areas
    if (moistureChanged || lcdNeedsUpdate) {
      lcd.setCursor(0, 0);
      lcd.print("Soil:");
      lcd.print(moisture);
      lcd.print("%   ");
    }

    if (wetStatusChanged || lcdNeedsUpdate) {
      lcd.setCursor(11, 0);
      lcd.print(moisture < moistureThreshold ? "DRY " : "WET ");
      lastMoistureWet = (moisture < moistureThreshold);
    }

    if (autoModeChanged || lcdNeedsUpdate) {
      lcd.setCursor(0, 1);
      if (!autoMode) {
        lcd.print("OFF ");
      } else if (manualActive) {
        lcd.print("MAN ");
      } else {
        lcd.print("AUTO");
      }
      lastAutoMode = autoMode;
    }

    if (wateringChanged || lcdNeedsUpdate) {
      lcd.setCursor(4, 1);
      lcd.print(" ");
      lcd.print(wateringCount);
      lcd.print("/");
      lcd.print(maxWatering);
      lcd.print(" ");
      lastWateringCount = wateringCount;
    }

    if (pumpChanged || lcdNeedsUpdate) {
      lcd.setCursor(7, 1);
      lcd.print(pumpState ? "ON " : "OFF");
      lastPumpState = pumpState;
    }

    if (wifiStatusChanged || lcdNeedsUpdate) {
      lcd.setCursor(11, 1);
      bool isConnected = (WiFi.status() == WL_CONNECTED);
      lcd.print(isConnected ? "WiFi" : "----");
      lastWiFiStatus = isConnected;
    }

    lcdNeedsUpdate = false;
  }
}

/* ====================================== */
void pumpOn() {
  digitalWrite(waterPump, LOW);
  pumpStart = millis();
  pumpState = true;
  lcdNeedsUpdate = true;
  logEvent("PUMP", "ON - Starting watering cycle");

  if (Blynk.connected()) {
    fromSystem = true;
    Blynk.virtualWrite(V1, 1);
    fromSystem = false;
    Blynk.logEvent("pump_on", "Pompa menyala!");
    lastBlynkCheck = millis();
  }
}

void pumpOff() {
  digitalWrite(waterPump, HIGH);
  pumpState = false;
  lastWatering = millis();
  lcdNeedsUpdate = true;

  if (!manualActive && wateringCount < 255) {
    wateringCount++;
  }

  Serial.print("[PUMP] OFF - Watering count: ");
  Serial.print((int)wateringCount);
  Serial.print("/");
  Serial.println((int)maxWatering);

  if (Blynk.connected()) {
    fromSystem = true;
    Blynk.virtualWrite(V1, 0);
    fromSystem = false;
    lastBlynkCheck = millis();
  }
}

/* ====================================== */
void pumpProtection() {
  if (pumpState && (millis() - pumpStart > pumpLimit)) {
    logEvent("SAFETY", "Pump timeout - safety shutoff activated!");
    pumpOff();
    if (Blynk.connected()) {
      Blynk.logEvent("pump_protect", "Pompa dimatikan!");
    }
  }
}

/* ====================================== */
void loop() {
  unsigned long currentTime = millis();

  // Throttle WiFi reconnection attempts
  if (WiFi.status() != WL_CONNECTED && (currentTime - lastWiFiAttempt > wifiRetryInterval)) {
    WiFi.begin(ssid, pass);
    lastWiFiAttempt = currentTime;
    logEvent("WIFI", "Attempting reconnection...");
  }

  if (WiFi.status() == WL_CONNECTED && !Blynk.connected()) {
    Blynk.connect(3000);
  }

  Blynk.run();
  timer.run();
}