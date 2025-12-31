#include <ESP8266WiFi.h>
#include <Arduino.h>

// 电机1控制引脚
#define MOTOR1_INA 15  // IO15-INA1
#define MOTOR1_INB 13  // IO13-INB1

// 电机2控制引脚  
#define MOTOR2_INA 12  // IO12-INA2
#define MOTOR2_INB 14  // IO14-INB2

#define BOOT_PIN 0

#define LED_PIN 16

bool motorRunning = false;
unsigned long lastLedToggle = 0;
bool ledState = false;
bool lastBootState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// 电机状态枚举
enum MotorState {
  MOTOR_STOP,     // 待机
  MOTOR_FORWARD,  // 正转
  MOTOR_REVERSE,  // 反转
  MOTOR_BRAKE     // 刹车
};

void setup() {
  Serial.begin(115200);
  Serial.println("ESP8266 电机控制程序启动");
  
  // 初始化电机控制引脚
  pinMode(MOTOR1_INA, OUTPUT);
  pinMode(MOTOR1_INB, OUTPUT);
  pinMode(MOTOR2_INA, OUTPUT);
  pinMode(MOTOR2_INB, OUTPUT);
  pinMode(BOOT_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  // 初始状态：待机
  setMotorState(1, MOTOR_STOP);
  setMotorState(2, MOTOR_STOP);
  digitalWrite(LED_PIN, LOW);

  Serial.println("电机控制引脚初始化完成");
}

void loop() {
  bool currentBootState = digitalRead(BOOT_PIN);

  if (currentBootState == LOW && lastBootState == HIGH) {
    if (millis() - lastDebounceTime > debounceDelay) {
      lastDebounceTime = millis();
      motorRunning = !motorRunning;

      if (motorRunning) {
        setMotorSpeed(1, MOTOR_FORWARD, 255);
        setMotorSpeed(2, MOTOR_FORWARD, 255);
        Serial.println("电机启动：满速正转");
      } else {
        setMotorState(1, MOTOR_STOP);
        setMotorState(2, MOTOR_STOP);
        digitalWrite(LED_PIN, LOW);
        Serial.println("电机停止");
      }
    }
  }

  lastBootState = currentBootState;

  if (motorRunning) {
    if (millis() - lastLedToggle >= 250) {
      lastLedToggle = millis();
      ledState = !ledState;
      analogWrite(LED_PIN, ledState ? 77 : 0);
    }
  }
}

// 设置电机状态
void setMotorState(int motorNum, MotorState state) {
  int inaPin = (motorNum == 1) ? MOTOR1_INA : MOTOR2_INA;
  int inbPin = (motorNum == 1) ? MOTOR1_INB : MOTOR2_INB;
  
  switch(state) {
    case MOTOR_STOP:    // 待机：INA=L, INB=L
      digitalWrite(inaPin, LOW);
      digitalWrite(inbPin, LOW);
      break;
      
    case MOTOR_FORWARD: // 正转：INA=H, INB=L  
      digitalWrite(inaPin, HIGH);
      digitalWrite(inbPin, LOW);
      break;
      
    case MOTOR_REVERSE: // 反转：INA=L, INB=H
      digitalWrite(inaPin, LOW);
      digitalWrite(inbPin, HIGH);
      break;
      
    case MOTOR_BRAKE:   // 刹车：INA=H, INB=H
      digitalWrite(inaPin, HIGH);
      digitalWrite(inbPin, HIGH);
      break;
  }
}

// PWM控制电机速度
void setMotorSpeed(int motorNum, MotorState direction, int speed) {
  int inaPin = (motorNum == 1) ? MOTOR1_INA : MOTOR2_INA;
  int inbPin = (motorNum == 1) ? MOTOR1_INB : MOTOR2_INB;
  
  // 限制速度范围 0-255
  speed = constrain(speed, 0, 255);
  
  if (direction == MOTOR_FORWARD) {
    // 正转：INA=PWM, INB=LOW
    analogWrite(inaPin, speed);
    digitalWrite(inbPin, LOW);
  } else if (direction == MOTOR_REVERSE) {
    // 反转：INA=LOW, INB=PWM
    digitalWrite(inaPin, LOW);
    analogWrite(inbPin, speed);
  } else {
    // 停止
    digitalWrite(inaPin, LOW);
    digitalWrite(inbPin, LOW);
  }
}

