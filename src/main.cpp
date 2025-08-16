#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SPIFFS.h>
#include <Preferences.h>

Preferences prefs;
AsyncWebServer server(80);

String ssidStored;
String passStored;
int controlPin;

void startSetupMode() {
  WiFi.softAP("ESP32_Setup", "12345678");
  Serial.println("AP Mode IP: " + WiFi.softAPIP().toString());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS, "/index.html", "text/html");
  });

  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS, "/style.css", "text/css");
  });

  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam("ssid", true) && request->hasParam("pass", true) && request->hasParam("pin", true)) {
      String ssid = request->getParam("ssid", true)->value();
      String pass = request->getParam("pass", true)->value();
      int pin = request->getParam("pin", true)->value().toInt();

      prefs.begin("settings", false);
      prefs.putString("ssid", ssid);
      prefs.putString("pass", pass);
      prefs.putInt("pin", pin);
      prefs.end();

      request->send(200, "text/html", "<h2>Saved! Rebooting...</h2>");
      delay(2000);
      ESP.restart();
    } else {
      request->send(400, "text/plain", "Missing parameters");
    }
  });

  server.begin();
}

String controlPage() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Control</title><link rel='stylesheet' href='style.css'></head><body>";
  html += "<h2>Control Pin " + String(controlPin) + "</h2>";
  html += "<a href='/on'><button>ON</button></a>";
  html += "<a href='/off'><button>OFF</button></a>";
  html += "</body></html>";
  return html;
}

void startControlMode() {
  pinMode(controlPin, OUTPUT);
  digitalWrite(controlPin, LOW);

  Serial.println("Connected! IP Address: " + WiFi.localIP().toString());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html", controlPage());
  });

  server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS, "/style.css", "text/css");
  });

  server.on("/on", HTTP_GET, [](AsyncWebServerRequest *request){
    digitalWrite(controlPin, HIGH);
    request->redirect("/");
  });

  server.on("/off", HTTP_GET, [](AsyncWebServerRequest *request){
    digitalWrite(controlPin, LOW);
    request->redirect("/");
  });

  server.begin();
}

void setup() {
  Serial.begin(115200);

  if (!SPIFFS.begin(true)) {
    Serial.println("Failed to mount SPIFFS");
    return;
  }

  prefs.begin("settings", true); // read-only
  ssidStored = prefs.getString("ssid", "");
  passStored = prefs.getString("pass", "");
  controlPin = prefs.getInt("pin", -1);
  prefs.end();

  if (ssidStored == "" || passStored == "" || controlPin == -1) {
    Serial.println("No saved credentials → Setup Mode");
    startSetupMode();
  } else {
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssidStored.c_str(), passStored.c_str());
    unsigned long startAttemptTime = millis();

    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
      delay(200);
      Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
      startControlMode();
    } else {
      Serial.println("\nFailed to connect → Setup Mode");
      startSetupMode();
    }
  }
}

void loop() {
  // Empty for Async server
}
