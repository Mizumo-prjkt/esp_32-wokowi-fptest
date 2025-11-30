#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define MOCK_SENSOR_TRIGGER_PIN 4
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Your VERIFIED Tailscale Funnel URL
const char* serverURL = "https://mikucentre.tail065755.ts.net/attendance";

void setup() {
  Serial.begin(115200); 
  
  // Setup Display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  // WiFi Connection
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED ) {
    delay(500);
    Serial.print(".");
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("WiFi Connected!");
  display.print(WiFi.localIP());
  display.display();
  delay(1000);

  pinMode(MOCK_SENSOR_TRIGGER_PIN, INPUT_PULLUP);

  display.setCursor(0, 10);
  display.println("System Ready");
  display.display();
  
  Serial.println("\nSYSTEM READY.");
  Serial.println("Type an ID (e.g. 101) in Serial or press the button.");
}

void loop() {
  // Trigger 1: Button Press
  if (digitalRead(MOCK_SENSOR_TRIGGER_PIN) == LOW) {
    sendAttendance(999);
    delay(1000); // Debounce
  }
  
  // Trigger 2: Serial Input (Keyboard)
  if (Serial.available() > 0) {
    int id = Serial.parseInt();
    if (id > 0) {
      sendAttendance(id);
    }
  }
}

void sendAttendance(int id) {
  if (WiFi.status() == WL_CONNECTED) {
    
    // 1. Setup Secure Client
    WiFiClientSecure client;
    client.setInsecure(); // Trust the Tailscale Let's Encrypt cert automatically

    HTTPClient http;

    // 2. Connect (The Correct Way)
    // We pass the secure 'client' into the begin function
    if (!http.begin(client, serverURL)) {
      Serial.println("Connection failed to initialize!");
      return;
    }

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Sending...");
    display.display();

    http.addHeader("Content-Type", "application/json");

    // Create JSON Payload
    String jsonPayload = "{\"student_id\": " + String(id) + ", \"device_id\": \"ESP32_Gate_1\"}";
    Serial.println("POSTing: " + jsonPayload);

    // 3. Send Request
    int httpResponseCode = http.POST(jsonPayload);

    // 4. Handle Response
    display.clearDisplay();
    display.setCursor(0,0);
    
    if (httpResponseCode == 200) {
      display.println("SUCCESS!");
      display.print("ID: "); display.println(id);
      
      // Optional: Print server response to Serial to verify logic
      String response = http.getString();
      Serial.println("Server replied: " + response);
      
    } else {
      display.println("FAILED");
      display.print("Error: "); display.println(httpResponseCode);
      Serial.print("Error Payload: ");
      Serial.println(http.getString());
    }
    display.display();

    http.end();
  } else {
    Serial.println("WiFi Disconnected");
  }
}