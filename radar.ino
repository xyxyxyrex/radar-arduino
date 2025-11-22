#define BLYNK_TEMPLATE_ID "TMPL6-xV8RBBw"
#define BLYNK_TEMPLATE_NAME "LEd"
#define BLYNK_AUTH_TOKEN "f7DiosdRlJPmT3hXXZsQscH9NyFZCstB"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Servo.h>
#include <WebSocketsServer.h>

// WiFi credentials
char ssid[] = "ZTE_2.4G_ej6hT5";
char pass[] = "SQbxe6ST";

// Sensor pins
const int trigPin = D7;
const int echoPin = D6;
const int servoPin = D4;

// Create components
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo radarServo;

// Radar scan variables
int angle = 0;
bool increasing = true;

// WebSocket server on port 81
WebSocketsServer webSocket = WebSocketsServer(81);

// Function to measure distance
float measureDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);  // timeout 30ms
  if (duration == 0) return -1; // no pulse
  float distance = duration * 0.0343 / 2;  // cm
  return distance;
}

// Broadcast radar data to all connected websocket clients
void broadcastRadarData(int angle, float distance) {
  char json[64];
  snprintf(json, sizeof(json), "{\"angle\":%d,\"distance\":%.2f}", angle, distance);
  webSocket.broadcastTXT(json);
}

// Handle websocket events (not used here, but required)
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  // You can add client message handling if needed
}

void setup() {
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Connecting...");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  lcd.clear();
  lcd.print("Radar System");
  delay(2000);
  lcd.clear();

  radarServo.attach(servoPin);
  radarServo.write(0);

  // Start WebSocket server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  Serial.println("Connected. IP address:");
  Serial.println(WiFi.localIP());  

  Serial.println("Setup complete");
  
}

void loop() {
  Blynk.run();
  webSocket.loop();

  // Rotate servo
  radarServo.write(angle);
  delay(200); // Allow servo to move

  // Measure distance
  float distance = measureDistance();

  // Display on LCD
  lcd.setCursor(0, 0);
  lcd.print("Angle:");
  lcd.print(angle);
  lcd.print("   ");

  lcd.setCursor(0, 1);
  lcd.print("Dist:");
  if (distance < 0) {
    lcd.print("Out of range  ");
  } else {
    lcd.print(distance);
    lcd.print(" cm   ");
  }

  // Send data to Blynk
  Blynk.virtualWrite(V1, angle);
  Blynk.virtualWrite(V2, distance < 0 ? 0 : distance);

  // Broadcast via WebSocket
  broadcastRadarData(angle, distance < 0 ? 0 : distance);

  // Update angle for next sweep
  if (increasing) {
    angle += 10;
    if (angle >= 180) increasing = false;
  } else {
    angle -= 10;
    if (angle <= 0) increasing = true;
  }

  delay(200);
}
