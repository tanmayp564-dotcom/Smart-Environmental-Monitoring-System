
#include <DHTesp.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>

// ---------------- PIN CONFIGURATION ----------------
#define DHT_PIN 19

#define LDR_PIN 34
#define RAIN_PIN 35

#define TRIG_PIN 5
#define ECHO_PIN 18

#define PIR_PIN 27

#define SDA_PIN 21
#define SCL_PIN 22

// ---------------- SENSOR OBJECTS ----------------
DHTesp dht;
Adafruit_BMP085 bmp;

// ---------------- SENSOR VARIABLES ----------------
float temperature = NAN;
float humidity = NAN;
float pressure = NAN;
float distance = -1;

int lightValue = 0;
int rainValue = 0;

bool motionDetected = false;
bool bmpAvailable = false;
bool dhtAvailable = false;

// ---------------- ALERT LIMITS ----------------
const float TEMP_LIMIT = 35.0;
const float HUMIDITY_LIMIT = 40.0;
const float DISTANCE_LIMIT = 100.0;

// ---------------- READ DHT22 ----------------
void readDHT22() {
  TempAndHumidity data = dht.getTempAndHumidity();

  if (dht.getStatus() == 0 &&
      !isnan(data.temperature) &&
      !isnan(data.humidity)) {

    temperature = data.temperature;
    humidity = data.humidity;
    dhtAvailable = true;

  } else {
    dhtAvailable = false;
    Serial.print("DHT22 ERROR: ");
    Serial.println(dht.getStatusString());
  }
}

// ---------------- READ BMP180 ----------------
void readBMP180() {
  if (bmpAvailable) {
    pressure = bmp.readPressure() / 100.0;
  } else {
    pressure = NAN;
  }
}

// ---------------- READ LDR ----------------
void readLDR() {
  lightValue = analogRead(LDR_PIN);
}

// ---------------- READ RAIN SIMULATOR ----------------
void readRain() {
  rainValue = analogRead(RAIN_PIN);
}

// ---------------- READ PIR ----------------
void readPIR() {
  motionDetected = digitalRead(PIR_PIN);
}

// ---------------- READ ULTRASONIC ----------------
float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

// ---------------- CHECK ALERTS ----------------
void checkAlerts() {

  Serial.println("\n========== ALERT STATUS ==========");

  // Agriculture alert
  if (dhtAvailable &&
      temperature > TEMP_LIMIT &&
      humidity < HUMIDITY_LIMIT) {

    Serial.println("AGRICULTURE ALERT!");
    Serial.println("High temperature and low humidity detected.");

  } else {
    Serial.println("Agriculture: NORMAL");
  }

  // Security alert
  if (motionDetected &&
      distance > 0 &&
      distance < DISTANCE_LIMIT) {

    Serial.println("SECURITY ALERT!");
    Serial.println("Motion detected near the monitored area.");

  } else {
    Serial.println("Security: NORMAL");
  }
}

// ---------------- PRINT JSON ----------------
void printJSON() {

  Serial.println("\n========== JSON DATA ==========");

  Serial.print("{");

  Serial.print("\"temperature\":");
  if (dhtAvailable) Serial.print(temperature);
  else Serial.print("null");

  Serial.print(",\"humidity\":");
  if (dhtAvailable) Serial.print(humidity);
  else Serial.print("null");

  Serial.print(",\"pressure\":");
  if (bmpAvailable) Serial.print(pressure);
  else Serial.print("null");

  Serial.print(",\"light\":");
  Serial.print(lightValue);

  Serial.print(",\"rain\":");
  Serial.print(rainValue);

  Serial.print(",\"distance\":");
  if (distance >= 0) Serial.print(distance);
  else Serial.print("null");

  Serial.print(",\"motion\":");
  Serial.print(motionDetected ? "true" : "false");

  Serial.println("}");
}

// ---------------- SETUP ----------------
void setup() {

  Serial.begin(115200);

  // Pin modes
  pinMode(LDR_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(PIR_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  analogReadResolution(12);

  // Initialize DHT22 on GPIO 19
  dht.setup(DHT_PIN, DHTesp::DHT22);

  // Initialize I2C and BMP180
  Wire.begin(SDA_PIN, SCL_PIN);
  bmpAvailable = bmp.begin();

  if (bmpAvailable) {
    Serial.println("BMP180 initialized!");
  } else {
    Serial.println("BMP180 initialization failed!");
  }

  Serial.println("DHT22 configured on GPIO 19");
  Serial.println("LDR initialized!");
  Serial.println("Rain simulator initialized!");
  Serial.println("HC-SR04 initialized!");
  Serial.println("PIR initialized!");

  delay(2500);

  Serial.println("\nENVIRONMENTAL MONITORING SYSTEM STARTED");
}

// ---------------- MAIN LOOP ----------------
void loop() {

  readDHT22();
  readBMP180();
  readLDR();
  readRain();
  readPIR();

  distance = readDistance();

  Serial.println("\n========== SENSOR READINGS ==========");

  if (dhtAvailable) {
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    Serial.println("Temperature/Humidity: UNAVAILABLE");
  }

  Serial.print("Pressure: ");
  if (bmpAvailable) Serial.print(pressure);
  else Serial.print("UNAVAILABLE");
  Serial.println(" hPa");

  Serial.print("Light: ");
  Serial.println(lightValue);

  Serial.print("Rain Analog Value: ");
  Serial.println(rainValue);

  Serial.print("Distance: ");
  if (distance >= 0) {
    Serial.print(distance);
    Serial.println(" cm");
  } else {
    Serial.println("No valid echo");
  }

  Serial.print("Motion: ");
  Serial.println(motionDetected ? "DETECTED" : "NOT DETECTED");

  checkAlerts();
  printJSON();

  delay(2500);
}
