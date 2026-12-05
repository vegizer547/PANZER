#pragma once
#include <Arduino.h>
#include <GyverPID.h>
#include <Wire.h>
#include "Adafruit_TCS34725.h"

#define CONTAKT_PIN -1

#define PWMA 14
#define PWMB 8
#define AIN1 13
#define AIN2 12
#define BIN1 10
#define BIN2 9
#define STBY 11
#define ENC_PIN0 16
#define ENC_PIN1 17
#define BTN_DEB 2
#define XSHUTL 18
#define XSHUTR 19
#define XSHUTM 15
#define BUZ 22
#define BUT 27

#define KOLEYA 105

//                              диаметр  кол.прорезей
const float DIST_PER_TICK = (PI * 55.5) / (26. * 2.); 

inline bool is_drive = 1;

inline const int SETPOINT = 3500;

inline GyverPID regulator(0.115, 0.0, 0.35, 10); // настроить // 0.5, 0, 0, 2 // 
inline GyverPID motors(5, 0, 0.2, 10);

inline Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_4X);
inline Adafruit_TCS34725 tcs2 = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_4X);

inline int speed = 65; //Скорость в процентах
inline int motor_sp = map(speed, 0, 100, 0, 255); // при sp = 26: msp = 66


