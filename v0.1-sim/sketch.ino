int waittime=120;
void hello(){
  for (int i=0;i<2;i++){
    digitalWrite(2,HIGH);
    delay(waittime);
    digitalWrite(2,LOW);
    delay(waittime);
    digitalWrite(15,HIGH);
    delay(waittime);
    digitalWrite(15,LOW);
    delay(waittime);
    digitalWrite(16,HIGH);
    delay(waittime);
    digitalWrite(16,LOW);
    delay(waittime);
    digitalWrite(17,HIGH);
    delay(waittime);
    digitalWrite(17,LOW);
    delay(waittime);
  }
}

void setup() {
//set up LED
  Serial.begin(115200);
  Serial.println("Hello, ESP32-S3!");
  pinMode(2,OUTPUT);
  pinMode(15,OUTPUT);
  pinMode(16,OUTPUT);
  pinMode(17,OUTPUT);
//say hello using LED.
  hello();

//set up HC-SR04
  pinMode(5,OUTPUT);
  pinMode(6,INPUT);

  //set up speed.
  pinMode(4,OUTPUT);
  pinMode(7,OUTPUT);
}

void loop() {
//HC-SR04
  digitalWrite(5,LOW);
  delayMicroseconds(2);
  digitalWrite(5,HIGH);
  delayMicroseconds(10);
  digitalWrite(5, LOW);
  float t=pulseIn(6,HIGH);
  Serial.println(0.017*t);
  delay(100);

//避障
  float distance=0.017*t;
  if (distance<10){
    goBack();
  } else if(distance<20){
    turn();
  } else{
    goStraight();
  }
}

void goBack(){
  digitalWrite(2,LOW);
  digitalWrite(15,HIGH);
  digitalWrite(16,LOW);
  digitalWrite(17,HIGH);
  analogWrite(4,127);
  analogWrite(7,127);
}
void turn(){
  digitalWrite(2,LOW);
  digitalWrite(15, HIGH);
  digitalWrite(16, HIGH);
  digitalWrite(17, LOW);
  analogWrite(4,127);
  analogWrite(7,127);
}
void goStraight(){
  digitalWrite(2,HIGH);
  digitalWrite(15, LOW);
  digitalWrite(16, HIGH);
  digitalWrite(17, LOW);
  analogWrite(4,255);
  analogWrite(7,255);
}
