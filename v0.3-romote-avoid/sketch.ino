#include <WiFi.h>
#include<PubSubClient.h>
WiFiClient espClient;
PubSubClient client(espClient);
int count=0;
String state="stop";

void callback(char* topic,byte* payload,unsigned int length){
  String cmd="";
  for (int i=0;i<length;i++){
    Serial.print((char)payload[i]);
    cmd+=(char)payload[i];
  }
  Serial.println( );
  if (cmd=="go"){
    Serial.println("The car goes forward");
    digitalWrite(1,HIGH);
    digitalWrite(2,LOW);
    digitalWrite(42,HIGH);
    digitalWrite(41,LOW);
    analogWrite(40,255);
    analogWrite(39,255);
    state =cmd;
  } else if (cmd=="stop"){
    Serial.println("The car stops immediately");
    digitalWrite(1,LOW);
    digitalWrite(2,LOW);
    digitalWrite(42,LOW);
    digitalWrite(41,LOW);
    analogWrite(40,0);
    analogWrite(39,0);
    state =cmd;
  } else if (cmd=="back"){
    Serial.println("The car goes backwards");
    digitalWrite(1,LOW);
    digitalWrite(2,HIGH);
    digitalWrite(42,LOW);
    digitalWrite(41,HIGH);
    analogWrite(40,127);
    analogWrite(39,127);
    state =cmd;
  } else if (cmd=="left"){
    Serial.println("The car turns left");
    digitalWrite(1,LOW);
    digitalWrite(2,HIGH);
    digitalWrite(42,HIGH);
    digitalWrite(41,LOW);
    analogWrite(40,128);
    analogWrite(39,128);
    state =cmd;
  } else if (cmd=="right"){
    Serial.println("The car turns right");
    digitalWrite(1,HIGH);
    digitalWrite(2,LOW);
    digitalWrite(42,LOW);
    digitalWrite(41,HIGH);
    analogWrite(40,128);
    analogWrite(39,128);
    state =cmd;
  } else{
    Serial.println("Something is wrong");
  }
  //v0.3
}




void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("Hello, ESP32-S3!");
  WiFi.begin("Wokwi-GUEST","",6);
  while (WiFi.status()!=WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");
  client.setServer("broker.hivemq.com",1883);
  client.setCallback(callback);
  while (!client.connected()){
    client.connect("jackie-car-8372");
    delay(500);
    Serial.print(".");
  }
  Serial.println("Client connected");
  client.subscribe("jackie/car/cmd");
  pinMode(5,OUTPUT);
  pinMode(6,INPUT);

  //add pinmode for LED
  pinMode(1,OUTPUT);
  pinMode(2,OUTPUT);
  pinMode(42,OUTPUT);
  pinMode(41,OUTPUT);
  pinMode(40,OUTPUT);
  pinMode(39,OUTPUT);
}




void loop() {
  client.loop();
  digitalWrite(5,LOW);
  delayMicroseconds(2);
  digitalWrite(5,HIGH);
  delayMicroseconds(10);
  digitalWrite(5,LOW);
  float t=pulseIn(6,HIGH);
  float d=0.017*t;

  //v0.3
  count++;
  if (count==10){
    client.publish("jackie/car/distance",String(d).c_str());
    count=0;
  }
  if (state=="go"){
    if (d<20){
      digitalWrite(1,LOW);
      digitalWrite(2,LOW);
      digitalWrite(42,LOW);
      digitalWrite(41,LOW);
      analogWrite(40,0);
      analogWrite(39,0);
      Serial.println("Obstacle!Auto stop.");
      client.publish("jackie/car/status","Auto stop : Obstacle");
      state="stop";
    } else if (d>20 && d<60){
      digitalWrite(1,HIGH);
      digitalWrite(2,LOW);
      digitalWrite(42,HIGH);
      digitalWrite(41,LOW);
      analogWrite(40,127);
      analogWrite(39,127);
    } else {
      digitalWrite(1,HIGH);
      digitalWrite(2,LOW);
      digitalWrite(42,HIGH);
      digitalWrite(41,LOW);
      analogWrite(40,255);
      analogWrite(39,255);
    }
  }
  delay(100);
}
