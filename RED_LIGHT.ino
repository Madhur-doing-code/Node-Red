#include <ESP8266WiFi.h>
#include <PubSubClient.h>

#define red_light D1
#define green_light D2
#define yellow_light D3
#define TRIG_PIN D5
#define ECHO_PIN D6

const char* ssid = "Dance";
const char* password = "12345678d";
const char* mqtt_server = "broker.hivemq.com";

WiFiClient espClient;
PubSubClient client(espClient);

int timer = 0;
int dist = 0;
int currentState = 1;

void setup_wifi() {
  Serial.begin(115200);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT...");

    if (client.connect("TrafficLightESP")) {
      Serial.println("MQTT Connected");
    } else {
      Serial.print("Failed, rc=");
      Serial.println(client.state());
      Serial.println("Retrying in 5 seconds...");
      delay(5000);
    }
  }
}

int distance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 400;
  }

  float d = duration * 0.034 / 2.0;

  Serial.print("Distance: ");
  Serial.print(d);
  Serial.println(" cm");

  return (int)d;
}

void publishData() {
  char distanceMsg[10];
  sprintf(distanceMsg, "%d", dist);
  client.publish("distance", distanceMsg);

  char timerMsg[10];
  sprintf(timerMsg, "%d", timer);
  client.publish("timer", timerMsg);
}

void redlight() {

  client.publish("stop", "true");
  client.publish("slow", "false");
  client.publish("go", "false");
  client.publish("state", "RED");

  timer = 60;
  dist = distance();

  if (dist < 20)
    timer = 10;
  else if (dist < 50)
    timer = 30;
  else
    timer = 60;

  for (timer; timer >= 0; timer--) {

    if (!client.connected())
      reconnect();

    client.loop();

    dist = distance();

    if (dist < 20 && timer > 10)
      timer = 10;
    else if (dist < 50 && timer > 30)
      timer = 30;

    publishData();

    digitalWrite(red_light, HIGH);
    digitalWrite(green_light, LOW);
    digitalWrite(yellow_light, LOW);

    Serial.print("RED Timer: ");
    Serial.println(timer);

    delay(1000);
  }

  digitalWrite(red_light, LOW);
}

void greenlight() {

  client.publish("stop", "false");
  client.publish("slow", "false");
  client.publish("go", "true");
  client.publish("state", "GREEN");

  timer = 60;
  dist = distance();

  if (dist < 20)
    timer = 60;
  else if (dist < 50)
    timer = 45;
  else
    timer = 20;

  for (; timer >= 0; timer--) {

    if (!client.connected())
      reconnect();

    client.loop();

    dist = distance();

    if (dist < 20 && timer < 60)
      timer = 60;
    else if (dist < 50 && timer < 45)
      timer = 45;

    publishData();

    digitalWrite(green_light, HIGH);
    digitalWrite(red_light, LOW);
    digitalWrite(yellow_light, LOW);

    Serial.print("GREEN Timer: ");
    Serial.println(timer);

    delay(1000);
  }

  digitalWrite(green_light, LOW);
}

void yellowlight() {

  client.publish("stop", "false");
  client.publish("slow", "true");
  client.publish("go", "false");
  client.publish("state", "YELLOW");

  timer = 2;

  for (; timer >= 0; timer--) {

    if (!client.connected())
      reconnect();

    client.loop();

    dist = distance();

    publishData();

    digitalWrite(yellow_light, HIGH);
    digitalWrite(red_light, LOW);
    digitalWrite(green_light, LOW);

    Serial.print("YELLOW Timer: ");
    Serial.println(timer);

    delay(1000);
  }

  digitalWrite(yellow_light, LOW);
}

void Switch() {
  if (currentState == 1) {
    redlight();
    currentState = 2;
  }
  else if (currentState == 2) {
    greenlight();
    currentState = 3;
  }
  else {
    yellowlight();
    currentState = 1;
  }
}

void setup() {

  pinMode(red_light, OUTPUT);
  pinMode(green_light, OUTPUT);
  pinMode(yellow_light, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  setup_wifi();

  client.setServer(mqtt_server, 1883);
}

void loop() {

  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  Switch();
}