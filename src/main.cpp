#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

#include "CBL2.h"
#include "TIVar.h"
#include <algorithm>

CBL2 cbl;

// user config

const char* ssid = "YourWiFi";
const char* password = "YourPassword";
const char* apiKey = "ssk-...";


// XIAO ESP32-C3 pins
const int tip  = 4;   // GPIO4
const int ring = 5;   // GPIO5

// global state 

#define MAXDATALEN 255

uint8_t header[16];
uint8_t dataBuf[MAXDATALEN];

bool wifiConnected = false;
bool aiMode = false;

String responseChunks[10];
int chunkCount = 0;
int chunkIndex = 0;
size_t chunkSize = 225;

// time sync

void syncTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");

  Serial.print("Syncing time");
  time_t now = time(nullptr);

  while (now < 100000) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
  }

  Serial.println("\nTime synced");
}

// wifi connection

void connectWifi() {
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  wifiConnected = true;
}

// www gpt com

String sendToChatGPT(String prompt) {

  HTTPClient http;
  http.begin("https://api.openai.com/v1/responses");

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + apiKey);

  JsonDocument doc;
  doc["model"] = "gpt-4.1";
  doc["input"] = prompt;
  doc["max_output_tokens"] = 350;

  String body;
  serializeJson(doc, body);

  int httpCode = http.POST(body);

  if (httpCode != 200) {
    http.end();
    return "HTTP Error";
  }

  String payload = http.getString();
  http.end();

  JsonDocument responseDoc;
  deserializeJson(responseDoc, payload);

  return responseDoc["output"][0]["content"][0]["text"].as<String>();
}

// TI responce

int onReceived(uint8_t type, enum Endpoint model, int datalen) {

  if (type != VarTypes82::VarString) return -1;

  String input = TIVar::strVarToString8x(dataBuf, model);
  Serial.println("Received from TI: " + input);

  if (input == "AI") {
    aiMode = true;
    return 0;
  }

  if (aiMode && wifiConnected) {

    String fullResponse = sendToChatGPT(input);

    chunkCount = (fullResponse.length() + chunkSize - 1) / chunkSize;
    chunkIndex = 0;

    for (int i = 0; i < chunkCount && i < 10; i++) {
      int start = i * chunkSize;
      int end = (int)std::min((size_t)((i + 1) * chunkSize),
                        (size_t)fullResponse.length());
      responseChunks[i] = fullResponse.substring(start, end);
    }

    Serial.println("AI response prepared.");
  }

  return 0;
}

// TI request

int onRequest(uint8_t type, enum Endpoint model, int* headerlen,
              int* datalen, data_callback* data_callback)
{
  if (type != VarTypes82::VarString) return -1;

  String outgoing;

  if (aiMode) {
    if (chunkIndex < chunkCount) {
      outgoing = responseChunks[chunkIndex++];
    } else {
      outgoing = "End";
      aiMode = false;
      chunkIndex = 0;
    }
  } else {
    outgoing = "Ready";
  }

  int len = TIVar::stringToStrVar8x(outgoing, dataBuf, model);
  if (len < 0) return -1;

  *datalen = len;

  memset(header, 0, sizeof(header));
  TIVar::intToSizeWord(len, header);
  header[2] = VarTypes82::VarString;
  header[3] = 0xAA;
  header[4] = 0x00;
  *headerlen = 13;

  return 0;
}

// setup

void setup() {

  Serial.begin(115200);
  delay(3000);

  Serial.println("BOOTING XIAO ESP32-C3");

  connectWifi();
  syncTime();

  cbl.setLines(tip, ring);
  cbl.resetLines();
  cbl.setupCallbacks(header, dataBuf, MAXDATALEN, onReceived, onRequest);

  Serial.println("TI Link Ready");
}

// loop

void loop() {
  cbl.eventLoopTick();
}