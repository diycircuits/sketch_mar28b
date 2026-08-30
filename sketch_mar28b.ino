#define BLYNK_PRINT Serial

// Blynk Credentials
#define BLYNK_TEMPLATE_ID "TMPL3hmihIjyQ"
#define BLYNK_TEMPLATE_NAME "SMART CITY"
#define BLYNK_AUTH_TOKEN "pmGsbbJRyK-HF12cGSdZ5LyxlN4gnwBD"
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>

// WiFi Credentials
char ssid[] = "Airtel_Zerotouch";
char pass[] = "Airtel@123";

// Define pins
#define RELAY_PIN 23
#define TEMP_SENSOR_PIN 4
#define FAN_IN1 18
#define FAN_IN2 19
#define MANUAL_SWITCH_PIN 15
#define BUZZER_PIN 2


// Temperature sensor setup
OneWire oneWire(TEMP_SENSOR_PIN);
DallasTemperature sensors(&oneWire);

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2); // Change address if needed

// Variables
float currentTemp = 0;
bool motorState = false;
bool manualOverride = false;
bool highTempAlert = false;

void setup() {
  // Initialize pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(FAN_IN1, OUTPUT);
  pinMode(FAN_IN2, OUTPUT);
  pinMode(MANUAL_SWITCH_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  digitalWrite(RELAY_PIN, LOW);
  
  // Start serial communication
  Serial.begin(115200);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.print("Induction Motor");
  lcd.setCursor(0, 1);
  lcd.print("Controller");
  
  // Start temperature sensor
  sensors.begin();
  
  // Connect to WiFi and Blynk
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    lcd.clear();
    lcd.print("Connecting WiFi");
  }
  
  Blynk.config(auth);
  while (!Blynk.connect()) {
    delay(500);
    lcd.clear();
    lcd.print("Connecting Blynk");
  }
  
  lcd.clear();
  lcd.print("Connected!");
  delay(2000);
}

void loop() {
  Blynk.run();
  
  // Read temperature
  sensors.requestTemperatures();
  currentTemp = sensors.getTempCByIndex(0);
  
  // Read manual switch
  if (digitalRead(MANUAL_SWITCH_PIN) == LOW) {
    manualOverride = true;
    motorState = !motorState;
    digitalWrite(RELAY_PIN, motorState ? HIGH : LOW);
    delay(300); // Debounce
  }
  
  // Update display
  updateDisplay();
  
  // Temperature control logic
  if (!highTempAlert) {
    if (currentTemp > 20 && currentTemp <= 40) {
      // Control fan speed based on temperature
      int fanSpeed = map(currentTemp, 20, 40, 50, 255);
      analogWrite(FAN_IN1, fanSpeed);
      digitalWrite(FAN_IN2, LOW);
    } 
    else if (currentTemp > 40) {
      // High temperature alert
      highTempAlert = true;
      digitalWrite(RELAY_PIN, LOW);
      motorState = false;
      digitalWrite(FAN_IN1, HIGH);
      digitalWrite(FAN_IN2, LOW);
      triggerAlarm();
    }
  } 
  else {
    if (currentTemp < 20) {
      highTempAlert = false;
      stopAlarm();
    }
  }
  
  // Send data to Blynk
  Blynk.virtualWrite(V0, currentTemp);
  Blynk.virtualWrite(V1, motorState);
  
  delay(1000);
}

void updateDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(currentTemp);
  lcd.print("C");
  
  lcd.setCursor(0, 1);
  if (highTempAlert) {
    lcd.print("ALERT! High Temp");
  } else if (currentTemp < 20 && !motorState) {
    lcd.print("Temp Low, Motor Off");
  } else {
    lcd.print("Motor: ");
    lcd.print(motorState ? "ON " : "OFF");
    lcd.print(" Fan: ");
    lcd.print(currentTemp > 20 ? "ON" : "OFF");
  }
}

void triggerAlarm() {
  for (int i = 0; i < 5; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN, LOW);
    delay(500);
  }
}

void stopAlarm() {
  digitalWrite(BUZZER_PIN, LOW);
}

// Blynk virtual pin handlers
BLYNK_WRITE(V1) {
  if (!highTempAlert) {
    motorState = param.asInt();
    digitalWrite(RELAY_PIN, motorState ? HIGH : LOW);
  }
}