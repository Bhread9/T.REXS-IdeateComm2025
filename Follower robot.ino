#include <esp_now.h>
#include <WiFi.h>

const int TRIG_PINS[4] = {2, 3, 4, 5};
const int ECHO_PINS[4] = {A0, A1, A2, A3};

uint8_t robotAddress[] = {0x20, 0x43, 0xA8, 0x64, 0x39, 0x40}; // savion ESP32 MAC

typedef struct struct_message {
  int distances[4];
} struct_message;

struct_message myData;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting 4-ultrasonic sensor ESP-NOW sender...");

  for (int i = 0; i < 4; i++) pinMode(TRIG_PINS[i], OUTPUT);

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, robotAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  for (int i = 0; i < 4; i++) {
    myData.distances[i] = readUltrasonicDistance(TRIG_PINS[i], ECHO_PINS[i]);
  }

  esp_err_t result = esp_now_send(robotAddress, (uint8_t *) &myData, sizeof(myData));
  if (result == ESP_OK) {
    Serial.printf("Sent: %d %d %d %d\n",
                  myData.distances[0],
                  myData.distances[1],
                  myData.distances[2],
                  myData.distances[3]);
  } else {
    Serial.println("Send error");
  }

  delay(100);
}

int readUltrasonicDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return -1;

  int distanceCm = (int)(0.0343 * duration / 2);
  return distanceCm;
}
