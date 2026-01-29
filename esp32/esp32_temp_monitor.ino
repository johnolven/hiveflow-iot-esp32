/*
 * ============================================================
 * ESP32 - IoT TEMPERATURE MONITOR WITH WiFi
 * ============================================================
 * Compatible with ESP32 Arduino Core 3.x (new LEDC API)
 * 
 * Author: John Olven
 * Project: HiveFlow IoT Demo
 * 
 * Components:
 *   - ESP32 DevKit V1
 *   - OLED 0.96" SSD1306 (I2C)
 *   - HW-507 (DHT11 Sensor - Temp & Humidity)
 *   - HW-478 (RGB LED SMD 5050 - Common cathode)
 * 
 * Features:
 *   - Reads temperature and humidity from DHT11
 *   - Displays data in real-time on OLED
 *   - Green LED = Normal, Red LED = Alert
 *   - Sends JSON via HTTP POST to webhook every 30 seconds
 *   - Auto WiFi reconnection
 * 
 * ============================================================
 */

// ==================== LIBRARIES ====================
#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// ==================== WiFi CONFIGURATION ====================
// ⚠️ CHANGE THESE VALUES TO YOUR WiFi NETWORK
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ==================== API CONFIGURATION ====================
// ⚠️ CHANGE THIS URL TO YOUR HIVEFLOW WEBHOOK ENDPOINT
const char* API_URL = "https://api.hiveflow.ai/api/triggers/flow/YOUR_FLOW_ID/YOUR_TOKEN";

// ==================== OLED CONFIGURATION ====================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// ==================== PIN CONFIGURATION ====================
// DHT11
#define DHT_PIN 4
#define DHT_TYPE DHT11

// RGB LED (Common cathode)
#define LED_RED_PIN 25
#define LED_GREEN_PIN 26
#define LED_BLUE_PIN 27

// ==================== SYSTEM SETTINGS ====================
const float TEMP_THRESHOLD = 30.0;              // Alert threshold (°C)
const unsigned long READ_INTERVAL = 2000;       // Read sensors every 2s
const unsigned long API_INTERVAL = 30000;       // Send to API every 30s

// ==================== GLOBAL OBJECTS ====================
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHT_PIN, DHT_TYPE);

// ==================== GLOBAL VARIABLES ====================
unsigned long lastReading = 0;
unsigned long lastAPICall = 0;
float temperature = 0;
float humidity = 0;
bool wifiConnected = false;
bool alertActive = false;
int sendCount = 0;

// ==================== RGB LED FUNCTIONS ====================
// New API for ESP32 Arduino Core 3.x

void setupLED() {
  // New API: use ledcAttach with frequency and resolution
  ledcAttach(LED_RED_PIN, 5000, 8);    // pin, freq, resolution
  ledcAttach(LED_GREEN_PIN, 5000, 8);
  ledcAttach(LED_BLUE_PIN, 5000, 8);
}

void setColorRGB(int red, int green, int blue) {
  // New API: ledcWrite uses PIN directly, not channel
  ledcWrite(LED_RED_PIN, red);
  ledcWrite(LED_GREEN_PIN, green);
  ledcWrite(LED_BLUE_PIN, blue);
}

void ledRed()    { setColorRGB(255, 0, 0); }
void ledGreen()  { setColorRGB(0, 255, 0); }
void ledBlue()   { setColorRGB(0, 0, 255); }
void ledYellow() { setColorRGB(255, 255, 0); }
void ledCyan()   { setColorRGB(0, 255, 255); }
void ledOff()    { setColorRGB(0, 0, 0); }

// ==================== WiFi FUNCTIONS ====================

void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.println(WIFI_SSID);
  display.display();
  
  ledBlue();
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    
    display.setCursor(0, 30);
    display.print("Attempt: ");
    display.println(attempts + 1);
    display.display();
    
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\nWiFi Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    
    ledGreen();
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Connected!");
    display.setCursor(0, 20);
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.display();
    
    delay(2000);
  } else {
    wifiConnected = false;
    Serial.println("\nWiFi Error");
    
    ledRed();
    
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("WiFi Error!");
    display.println("Offline mode...");
    display.display();
    
    delay(2000);
  }
}

// ==================== API FUNCTIONS ====================

void sendDataToAPI(float temp, float hum) {
  if (!wifiConnected || WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected");
    return;
  }
  
  HTTPClient http;
  http.begin(API_URL);
  http.addHeader("Content-Type", "application/json");
  
  String jsonData = "{";
  jsonData += "\"temperature\": " + String(temp, 2) + ",";
  jsonData += "\"humidity\": " + String(hum, 2) + ",";
  jsonData += "\"alert\": " + String(alertActive ? "true" : "false") + ",";
  jsonData += "\"threshold\": " + String(TEMP_THRESHOLD, 1) + ",";
  jsonData += "\"device\": \"ESP32-Monitor\"";
  jsonData += "}";
  
  Serial.println("Sending: " + jsonData);
  
  int httpCode = http.POST(jsonData);
  
  if (httpCode > 0) {
    Serial.print("HTTP: ");
    Serial.println(httpCode);
    if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
      sendCount++;
      ledCyan();
      delay(200);
    }
  } else {
    Serial.print("Error: ");
    Serial.println(http.errorToString(httpCode));
  }
  
  http.end();
}

// ==================== OLED FUNCTIONS ====================

void displayDataOLED(float temp, float hum, bool alert) {
  display.clearDisplay();
  
  // Header
  display.setTextSize(1);
  display.setCursor(0, 0);
  if (wifiConnected && WiFi.status() == WL_CONNECTED) {
    display.print("WiFi:OK Sent:");
    display.print(sendCount);
  } else {
    display.print("WiFi: OFFLINE");
  }
  
  display.drawLine(0, 10, 127, 10, WHITE);
  
  // Temperature
  display.setTextSize(2);
  display.setCursor(0, 15);
  display.print("T:");
  display.print(temp, 1);
  display.print("C");
  
  // Humidity
  display.setCursor(0, 35);
  display.print("H:");
  display.print(hum, 0);
  display.print("%");
  
  display.drawLine(0, 52, 127, 52, WHITE);
  
  // Status
  display.setTextSize(1);
  display.setCursor(0, 56);
  if (alert) {
    display.print("!! ALERT: High Temp");
  } else {
    display.print("Status: Normal [OK]");
  }
  
  display.display();
}

void displaySensorError() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("DHT11 SENSOR ERROR");
  display.println("");
  display.println("Check connection");
  display.display();
  
  ledYellow();
  delay(250);
  ledOff();
  delay(250);
}

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32 IoT Monitor ===");
  
  // RGB LED
  setupLED();
  ledYellow();
  
  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED Error!");
    while (true) {
      ledRed();
      delay(500);
      ledOff();
      delay(500);
    }
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.println("ESP32 IoT Monitor");
  display.display();
  
  // DHT11
  dht.begin();
  Serial.println("DHT11 OK");
  
  delay(2000);
  
  // WiFi
  connectWiFi();
  
  Serial.println("System ready!");
  Serial.print("Threshold: ");
  Serial.print(TEMP_THRESHOLD);
  Serial.println(" C");
}

// ==================== LOOP ====================

void loop() {
  unsigned long currentTime = millis();
  
  // Read sensors
  if (currentTime - lastReading >= READ_INTERVAL) {
    lastReading = currentTime;
    
    float newTemp = dht.readTemperature();
    float newHum = dht.readHumidity();
    
    if (isnan(newTemp) || isnan(newHum)) {
      Serial.println("DHT11 Error");
      displaySensorError();
      return;
    }
    
    temperature = newTemp;
    humidity = newHum;
    
    // Evaluate threshold
    if (temperature >= TEMP_THRESHOLD) {
      alertActive = true;
      ledRed();
    } else {
      alertActive = false;
      ledGreen();
    }
    
    displayDataOLED(temperature, humidity, alertActive);
    
    Serial.print("T: ");
    Serial.print(temperature);
    Serial.print("C | H: ");
    Serial.print(humidity);
    Serial.print("% | ");
    Serial.println(alertActive ? "ALERT!" : "OK");
  }
  
  // Send to API
  if (currentTime - lastAPICall >= API_INTERVAL) {
    lastAPICall = currentTime;
    sendDataToAPI(temperature, humidity);
    
    if (alertActive) ledRed();
    else ledGreen();
  }
  
  // Blink on alert
  if (alertActive) {
    static unsigned long lastBlink = 0;
    static bool ledOn = true;
    
    if (currentTime - lastBlink > 500) {
      lastBlink = currentTime;
      ledOn = !ledOn;
      if (ledOn) ledRed();
      else setColorRGB(80, 0, 0);
    }
  }
  
  // Reconnect WiFi if lost
  if (wifiConnected && WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost...");
    wifiConnected = false;
    connectWiFi();
  }
}

/*
 * WIRING:
 * 
 * OLED SSD1306:
 *   VCC → 3.3V
 *   GND → GND
 *   SCL → GPIO 22
 *   SDA → GPIO 21
 * 
 * DHT11 (HW-507):
 *   + → 3.3V
 *   - → GND
 *   S → GPIO 4
 * 
 * RGB LED (HW-478):
 *   R → GPIO 25 (+ 220Ω resistor)
 *   G → GPIO 26 (+ 220Ω resistor)
 *   B → GPIO 27 (+ 220Ω resistor)
 *   - → GND
 */
