/*
 * Finger Recognition Sound Receiver (ESP32-WROVER-E)
 * 
 * This code receives finger count signals from the ESP32-CAM transmitter
 * and plays a beep sound the corresponding number of times.
 */

 #include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>

// Pin Configuration
#define BUZZER_PIN 22
const int BUZZ_FREQ = 2000;   // ~2.4 kHz
#define BUZZER_RESOLUTION 8   // 8-bit PWM

// Sound Settings
const int BEEP_PAUSE = 500;        // Pause between beeps in milliseconds

// Wifi setup
#define SSID1 "ssid"
#define PWD1 "password"

WebServer server(80);

void handleNotFound()
{
  String message = "Server is running!\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  server.send(200, "text / plain", message);
}

void setup() {
  // Initialize serial communication at 115200 baud
  Serial.begin(115200);
  
  // Initialize buzzer pin
  ledcAttach(BUZZER_PIN, 2000, 8); // pin, frequency, resolution


  // ledcAttach(BUZZER_PIN, BUZZER_FREQ, BUZZER_RESOLUTION);
  // digitalWrite(BUZZER_PIN, LOW);
  // ledcAttach(BUZZER_PIN, BEEP_FREQUENCY, BUZZER_RESOLUTION);
  
  IPAddress ip;
  WiFi.mode(WIFI_AP);                             // create AP
  WiFi.softAP("ESP32-Ope-WRover", "123456789");        // SSID + password
  ip = WiFi.softAPIP();                 // default is 192.168.4.1
 
  Serial.println("Device is Access Point");
  Serial.println("AP IP address: ");
  Serial.println(ip);
  Serial.print("Stream Link: http://");
  Serial.print(ip);


  server.on("/beep", HTTP_POST, handleBeep);
  server.on("/", HTTP_GET, handleRoot);

  server.onNotFound(handleNotFound);
  
  server.begin();
}

void loop() {
  server.handleClient();
}

// Handle POST to /beep
void handleBeep() {
  String body;

  if (server.hasArg("plain")) {
    body = server.arg("plain");
  } else if (server.hasArg("count")) {
    body = server.arg("count");
  } else if (server.args() > 0) {
    body = server.arg(0);
  }

  Serial.print("Received: [");
  Serial.print(body);
  Serial.println("]");

  int count = body.toInt();

  if (count >= 1 && count <= 5) {
    playBeeps(count);
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Invalid count");
  }
}



// Simple homepage
void handleRoot() {
  String html = "<h1>ESP32 Beep Server</h1>";
  html += "<p>IP: " + WiFi.localIP().toString() + "</p>";
  html += "<p>POST number 1-5 to /beep</p>";
  server.send(200, "text/html", html);
}

/**
 * Play a single beep
 */
void playBeep() {
  ledcWriteTone(BUZZER_PIN, BUZZ_FREQ); // ON
  delay(BEEP_PAUSE);
  ledcWriteTone(BUZZER_PIN, 0);    // OFF
  delay(BEEP_PAUSE);
}

/**
 * Play multiple beeps
 * @param count Number of beeps to play
 */
void playBeeps(int count) {
  Serial.print("Playing ");
  Serial.print(count);
  Serial.println(" beeps...");

  for (int i = 0; i < count; i++) {
    ledcWriteTone(BUZZER_PIN, BUZZ_FREQ); // ON
    delay(BEEP_PAUSE);
    ledcWriteTone(BUZZER_PIN, 0);    // OFF

    if (i < count - 1) {
      delay(BEEP_PAUSE);
    }
  }

  Serial.println("Done!");
}

