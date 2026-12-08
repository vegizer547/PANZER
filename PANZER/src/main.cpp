#include "config.h"
#include "line/line.h"
#include "motors/motors.h"
#include "sensor/encoders/encoders.h"
#include "dop_dunc/buz.h"
#include "sensor/distance/distance.h"
#include "sensor/button/button.h"

void setup()
{
  Serial.begin(9600);
  Serial2.setTX(20);
  Serial2.setRX(21);
  Serial2.begin(9600);
  Serial2.setTimeout(5);
  delay(200);

  pinMode(29, INPUT);
  pinMode(0, OUTPUT);  //s0
  pinMode(1, OUTPUT);  //s1
  pinMode(2, OUTPUT);  //s2
  pinMode(3, OUTPUT);  //s3
  pinMode(PWMA, OUTPUT);
  pinMode(PWMB, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  pinMode(XSHUTL, OUTPUT);
  pinMode(XSHUTR, OUTPUT);
  pinMode(XSHUTM, OUTPUT);
  pinMode(BUZ, OUTPUT);
  pinMode(BUT, INPUT_PULLUP);

  regulator.setDirection(NORMAL);
  regulator.setLimits(-255, 255);
  regulator.setpoint = SETPOINT;

  motors.setDirection(REVERSE);
  motors.setLimits(-255, 255);
  
  attachInterrupt(digitalPinToInterrupt(ENC_PIN0), l_InterruptHandler, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_PIN1), r_InterruptHandler, CHANGE);
  
  
  InitDistSensors();
  InitColor();

  buz_pic(50);
  //ManualCalib();
  //buz_pic(50);
  delay(500);

  //left(90);

  //Print_MAX_MIN_Line();
}

void loop()
{
  //checkSerialPID();
  //goLine();
  //PrintLineData();
  //Блок линии не рабоатет из за аппаратной части 

  //PrintColor(); // рабоатет
  //ColorHandler(); // Первичный тест проходит, необходимо тестировать на трассе
  printDist(); //работает
  safeZone(); // надо тестить на трассе

  getBtnState();
}