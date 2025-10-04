// Define the analog pin connected to the LDR sensor
#include <ESP32Servo.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define LDR_PIN 10
#define LED_PIN 11
#define SERVO_PIN1 12

#define IR_RECIEVER 1
#define IR_TRIGGER 2

#define DIAMETER 30
#define DARKNESS_THRESHOLD 3500
#define SPEED_THRESHOLD 15
#define SPOKES 6

#define BLYNK_TEMPLATE_ID "ID"
#define BLYNK_TEMPLATE_NAME "NAME"
#define BLYNK_AUTH_TOKEN "TOKEN"

unsigned long previous_millis_velocity;
unsigned long previous_millis_lighting;
unsigned long prev_millis;
int prev_state = 0;
int current_ir = 0;
int pass = 0;
bool countable = 1;
int rps;
bool crashable = true;

const char* ssid = "HOTSPOT";
const char* password = "PASSWORD";

const char* mqtt_server = "blynk.cloud";
const int mqtt_port = 1883;

WiFiClient espClient;
PubSubClient client(espClient);
 Servo servo1;

String pubTopic = String("ds/") + "V1";
String pubTopic2 = String("ds/") + "V2";
String subTopic = "downlink/#";
String payload;
String payload2;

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
    Serial.println("crash toggled");
    crashable = true;
    payload = "crash manually resetted";
    client.publish(pubTopic.c_str(), payload.c_str());
    delay(500);
    payload = "No problems";
    client.publish(pubTopic.c_str(), payload.c_str());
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
  if (current_millis - previous_millis_lighting >= 9000){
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
  } 
  previous_millis_lighting = current_millis;
}

void servo(int speed){
  if(speed >= SPEED_THRESHOLD){
    servo1.write(181);
  }
  else{
    servo1.write(1);
  }
}

void crash(unsigned long current_millis){
  bool state;
  int deceleration = 1000;
  if (deceleration > 500){
    state = true;
  }
  else{
    state = false;
  }
  if (state == true){
      payload = "crashed please send help";
      crashable = false;
  }
  else{
      payload = "No problems";
      crashable = true;
  }
  if (crashable = false){
    client.publish(pubTopic.c_str(), payload.c_str());
  }
}

int velocity(unsigned long current_millis) {
  current_ir = analogRead(IR_RECIEVER);
  Serial.println(current_ir);
  if (prev_state > 3500 && current_ir < 500 && countable == 1) {
    pass++;
    countable = 0;
    Serial.println(pass);
  }
  if (current_ir >= 3001){
    countable = 1;
    prev_state = current_ir;

  }
  if (current_millis - previous_millis_velocity >= 5000) {
    rps = (pass/ SPOKES) / 5; 
    pass = 0;
    previous_millis_velocity = current_millis; 
    payload2 = rps; 
    client.publish(pubTopic.c_str(), payload.c_str());
  }
  return rps;
}

void setup() {
  // Start the Serial Monitor at 115200 baud rate for printing values
  Serial.begin(115200);

  //non-iot setup
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(IR_RECIEVER, INPUT);
  pinMode(IR_TRIGGER, OUTPUT);
  servo1.attach(SERVO_PIN1);
  servo1.write(1);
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
  delay(20);
  unsigned long current_millis = millis();
  if (!client.connected()) { // Keep connection between ESP32 and Blynk
    reconnect();
  }
  client.loop();
  crash(current_millis);
  lighting(current_millis);
  int speed = velocity(current_millis) * DIAMETER;
  servo(speed);
  if (crashable = false){
    if (current_millis - prev_millis >= 500)
      {
        digitalWrite(LED_PIN, HIGH);
        delay(500);
        digitalWrite(LED_PIN, LOW);
      }

  }
}
