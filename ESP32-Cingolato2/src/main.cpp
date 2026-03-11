#include <Arduino.h>
#include <WiFiManager.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>
#include <ESPmDNS.h>
#include <web/index_gz.h> 
#include <AsyncJson.h>     
#include <ArduinoJson.h>   

// --- HW CONFIGURATION --- 
#define SERVO1_PIN 4  // Left Motor
#define SERVO2_PIN 3   // Right Motor
#define SERVO3_PIN 2   // Bucket (Benna)

Servo servo1;
Servo servo2;
Servo servo3;

// --- CALIBRATION ---
const int STOP_US = 1562; 
const int MAX_DELTA = 500; // Max excursion (Speed 100%)

// --- STATE VARIABLES ---
int targetUsLeft = STOP_US;
int targetUsRight = STOP_US;

// Current values for ramping
float currentUsLeft = STOP_US;
float currentUsRight = STOP_US;

const float RAMP_STEP = 5.0; 

AsyncWebServer server(80);


// ============================================================================
//                 DRIVE LOGIC (MIXING)
// ============================================================================

void updateTargets(int x, int y) {
  
  int rawLeft = y + x;
  int rawRight = y - x;

  // Normalize to 100%
  rawLeft = constrain(rawLeft, -100, 100);
  rawRight = constrain(rawRight, -100, 100);

  // Map to Microseconds 
  int deltaLeft = map(rawLeft, -100, 100, -MAX_DELTA, MAX_DELTA);
  int deltaRight = map(rawRight, -100, 100, -MAX_DELTA, MAX_DELTA);

  // Set targets
  targetUsLeft = STOP_US + deltaLeft;  
  targetUsRight = STOP_US - deltaRight; 
}

// ============================================================================
//                 SETUP
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Boot ESP32 - Proportional + Ramping");

  // Servo Frequency
  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);
  servo3.setPeriodHertz(50);

  // Attach Pins
  servo1.attach(SERVO1_PIN, 500, 2400); // Pin 3
  servo2.attach(SERVO2_PIN, 500, 2400); // Pin 2
  servo3.attach(SERVO3_PIN, 500, 2400); // Pin 4 (Benna)

  // Initialize Motors to STOP
  servo1.writeMicroseconds(STOP_US);
  servo2.writeMicroseconds(STOP_US);
  
  // Initialize Bucket to Closed/Down (0 degrees)
  servo3.write(0);

  WiFiManager wifiManager;
  wifiManager.setConnectTimeout(10);
  
  // BOOT button for reset (GPIO 0)
  pinMode(0, INPUT_PULLUP);
  if(digitalRead(0) == LOW) {
    wifiManager.resetSettings();
    ESP.restart();
  }
  
  WiFi.setSleep(WIFI_PS_NONE);
  wifiManager.autoConnect("ESP32-Tank-Pro-2");

  if (MDNS.begin("cingolato2")) {
      MDNS.addService("http", "tcp", 80);
  }
  Serial.println(WiFi.localIP());


  // --- ROUTES ---
  
  // 1. Index
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
     if (request->hasHeader("If-None-Match") && request->header("If-None-Match").equals(index_gz_sha)) {
        request->send(304); return;
     }
     AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html", index_gz, index_gz_len);
     response->addHeader("Content-Encoding", "gzip");
     response->addHeader("ETag", index_gz_sha);
     request->send(response);
  });

  // 2. Drive Motors
  server.on("/motor/drive", HTTP_POST, [](AsyncWebServerRequest *request) {
    int x = 0; 
    int y = 0;
    if (request->hasParam("x")) x = request->getParam("x")->value().toInt();
    if (request->hasParam("y")) y = request->getParam("y")->value().toInt();
    
    updateTargets(x, y);
    request->send(200, "text/plain", "OK");
  });

  // 3. Bucket (Benna) Control
 server.on("/motor/benna", HTTP_POST, [](AsyncWebServerRequest *request) {
    int updown = 0;  
    if (request->hasParam("updown")) updown = request->getParam("updown")->value().toInt(); 
 
    if (updown == 1) {
        servo3.write(0);   // "Su" 
    } 
    else if (updown == -1) {
        servo3.write(90);  // "Giù"
    }

    request->send(200, "text/plain", "OK");
  });

  // 4. Status
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request) { 
    AsyncJsonResponse *response = new AsyncJsonResponse();
    JsonObject root = response->getRoot();
 
    bool isMoving = (targetUsLeft != STOP_US) || (targetUsRight != STOP_US);
    
    root["busy"] = isMoving; 
    root["rssi"] = WiFi.RSSI(); 

    response->setLength();
    request->send(response);
  });

  server.begin();
}

// ============================================================================
//                 MAIN LOOP
// ============================================================================

void loop() {
 
  // Left Motor Ramping
  if (abs(currentUsLeft - targetUsLeft) > RAMP_STEP) {
    if (currentUsLeft < targetUsLeft) currentUsLeft += RAMP_STEP;
    else currentUsLeft -= RAMP_STEP;
  } else {
    currentUsLeft = targetUsLeft; 
  }

  // Right Motor Ramping
  if (abs(currentUsRight - targetUsRight) > RAMP_STEP) {
    if (currentUsRight < targetUsRight) currentUsRight += RAMP_STEP;
    else currentUsRight -= RAMP_STEP;
  } else {
    currentUsRight = targetUsRight;
  }

  // Write to Drive Motors ONLY
  servo1.writeMicroseconds((int)currentUsLeft);
  servo2.writeMicroseconds((int)currentUsRight); 
  
}