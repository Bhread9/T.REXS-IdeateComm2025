#include <ESP32Servo.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define LDR_PIN 10
#define LED_PIN 11
#define SERVO_PIN1 12
#define SERVO_PIN2 13

#define DARKNESS_THRESHOLD 2500
#define SPEED_THRESHOLD 500

#define BLYNK_TEMPLATE_ID ""
#define BLYNK_TEMPLATE_NAME ""
#define BLYNK_AUTH_TOKEN ""

unsigned long previous_millis;

int speed = 500;
const char* ssid = "wifi name";
const char* password = "password";

const char* mqtt_server = "blynk.cloud";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);
Servo servo1;
Servo servo2;

String pubTopic = String("ds/") + "V1";
String subTopic = "downlink/#";
String payload;


void callback(char* topic, byte* message, unsigned int length) {
  Serial.print("📩 Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  String payload;
  for (unsigned int i = 0; i < length; i++) {
    payload += (char)message[i];
  }
  Serial.println(payload);
  if (payload.equalsIgnoreCase("1")) {
    Serial.println("LED turned on");
    digitalWrite(LED_BUILTIN, HIGH);
  } else if (payload.equalsIgnoreCase("0")) {
    Serial.println("LED turned off");
    digitalWrite(LED_BUILTIN, LOW);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP32 IoT Device", "device", BLYNK_AUTH_TOKEN)) {
      Serial.println(" connected ✅");
      client.subscribe(subTopic.c_str());
      Serial.print("Subscribed to: ");
      Serial.println(subTopic);
    } else {
      Serial.print(" failed, rc=");
      Serial.print(client.state());
      Serial.println(" retry in 5s");
      delay(5000);
    }
  }
}

void lighting(unsigned long current_millis){
  int ldrValue = 0;
  if (current_millis - previous_millis >= 9000){
    ldrValue = analogRead(LDR_PIN);

    // Print the LDR  to the Serial Monitor
    Serial.print("LDR Value = ");
    Serial.println(ldrValue);
   if (ldrValue >= DARKNESS_THRESHOLD){
      digitalWrite(LED_PIN, HIGH);
    }
    else{
      digitalWrite(LED_PIN,LOW);
    }
    previous_millis = current_millis;
  }
}

void servo(int speed){
  if(speed >= SPEED_THRESHOLD){
    servo1.write(181);
    servo2.write(181);
  }
  else{
    servo1.write(1);
    servo2.write(1);
  }
}

void crash(){
  bool state;
  int deceleration = 2;
  if (deceleration % 2 == 0){
    state = true;
  }
  if (state == true){
      payload = "crashed please send help";
      client.publish(pubTopic.c_str(), payload.c_str());
      Serial.println("published");
  }
  else{
      payload = "No problems";
  }
  Serial.println(payload);
}




void setup() {
  // Start the Serial Monitor at 115200 baud rate for printing values
  Serial.begin(115200);

  //non-iot setup
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  servo1.attach(SERVO_PIN1);
  servo2.attach(SERVO_PIN2);
  servo1.write(1);
  servo2.write(1);
  
  //IoT
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected");

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  }

void loop() {
  unsigned long current_millis = millis();
  if (!client.connected()) { // Keep connection between ESP32 and Blynk
    reconnect();
  }
  client.loop();
  crash();
  lighting(current_millis);
  servo(speed);
}
