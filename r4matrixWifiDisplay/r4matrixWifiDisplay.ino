#include "ArduinoGraphics.h"
#include "Arduino_LED_Matrix.h"
#include <WiFiS3.h>
#include "index.h"

ArduinoLEDMatrix matrix;

char ssid[] = "####";
char pass[] = "####";

WiFiServer server(80);

String displayText = "HELLO WORLD!";


// 🌐 URL Decode
String urlDecode(String input) {
  String decoded = "";
  char temp[3];

  for (int i = 0; i < input.length(); i++) {
    if (input[i] == '%') {
      if (i + 2 < input.length()) {
        temp[0] = input[i + 1];
        temp[1] = input[i + 2];
        temp[2] = '\0';
        decoded += (char) strtol(temp, NULL, 16);
        i += 2;
      }
    } else if (input[i] == '+') {
      decoded += ' ';
    } else {
      decoded += input[i];
    }
  }

  return decoded;
}


// 🔤 ASCII-safe text
String sanitizeText(String input) {
  String output = "";

  for (int i = 0; i < input.length(); i++) {
    char c = input[i];

    if (c >= 32 && c <= 126) {
      output += c;
    } else {
      output += '?'; // fallback for Unicode
    }
  }

  return output;
}


// 📡 Show IP on matrix
void showIP(IPAddress ip) {
  matrix.beginDraw();
  matrix.stroke(0xFFFFFFFF);
  matrix.textScrollSpeed(40);

  matrix.textFont(Font_4x6);
  matrix.beginText(0, 1, 0xFFFFFF);

  matrix.println("IP: " + ip.toString());

  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();

  delay(4000);
}


// 🧠 Extract POST parameter
String extractPOST(String body, String key) {
  int start = body.indexOf(key + "=");
  if (start == -1) return "";

  int valueStart = start + key.length() + 1;
  int valueEnd = body.indexOf("&", valueStart);

  if (valueEnd == -1)
    valueEnd = body.length();

  return body.substring(valueStart, valueEnd);
}


void setup() {
  Serial.begin(9600);
  delay(2000);

  matrix.begin();

  Serial.print("Connecting to WiFi");

  int status = WL_IDLE_STATUS;
  while (status != WL_CONNECTED) {
    status = WiFi.begin(ssid, pass);
    Serial.print(".");
    delay(3000);
  }

  Serial.println("\nConnected!");

  IPAddress ip = WiFi.localIP();
  Serial.print("IP: ");
  Serial.println(ip);

  showIP(ip);

  server.begin();
}


void loop() {
  WiFiClient client = server.available();

  if (client) {
    String request = "";
    String body = "";
    bool isPOST = false;

    // 🔹 Read headers
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;

        if (request.startsWith("POST")) {
          isPOST = true;
        }

        if (request.endsWith("\r\n\r\n")) {
          break;
        }
      }
    }

    // 🔹 Read POST body
    if (isPOST) {
      delay(10);

      while (client.available()) {
        char c = client.read();
        body += c;
      }

      Serial.println("POST Body:");
      Serial.println(body);

      String rawText = extractPOST(body, "text");

      if (rawText.length() > 0) {
        rawText = urlDecode(rawText);
        displayText = sanitizeText(rawText);

        Serial.print("New Text: ");
        Serial.println(displayText);
      }
    }

    // 🌐 Send HTML page
    client.println("HTTP/1.1 200 OK");
    client.println("Content-type:text/html; charset=UTF-8");
    client.println();

    client.println(webpage);

    client.stop();
  }

  // 🖥 LED display loop
  matrix.beginDraw();
  matrix.stroke(0xFFFFFF);
  matrix.textScrollSpeed(50);

  matrix.textFont(Font_4x6);
  matrix.beginText(0, 1, 0xFFFFFF);

  matrix.println("   " + displayText + "   ");

  matrix.endText(SCROLL_LEFT);
  matrix.endDraw();

  delay(200);
}