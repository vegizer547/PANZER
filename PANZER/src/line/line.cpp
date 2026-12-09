#include "line.h"
#include "motors/motors.h"
#include "sensor/encoders/encoders.h"
#include "dop_dunc/buz.h"
#include "sensor/distance/distance.h"
#include "sensor/button/button.h"


static line_data line[LSC];

const line_data* GetLine()
{
    return line;
}

void ReadRawLine()
{
    for (int a = 0; a < 8; a++)
    {
        digitalWrite(0, bitRead(a, 0));
        digitalWrite(1, bitRead(a, 1));
        digitalWrite(2, bitRead(a, 2));
        // Если GP3 прижат к LOW в setup(), его можно не дёргать каждый раз

        delayMicroseconds(5); // Даём сигналу и конденсатору АЦП стабилизироваться
        line[a].raw = analogRead(26);
    }
}

/*void ReadRawLine()
{
    for (int i = 0; i < LSC; i++)
        line[i].raw = analogRead(LINE_PIN[i]);
}*/

void Print_MAX_MIN_Line()
{
    for (int i = 0; i < LSC; i++)
    {
        Serial.print(line[i].min);
        Serial.print("   ");
    }
    Serial.println();
    for (int i = 0; i < LSC; i++)
    {
        Serial.print(line[i].max);
        Serial.print("   ");
    }
    Serial.println();
}

static uint64_t last_print = millis();

void PrintLineData()
{
    if (millis() - last_print >= 50)
    {
        ReadCalibratedLine();
        for (int i = 0; i < LSC; i++)
        {
            Serial.print(i);
            Serial.print(": ");
            Serial.print(line[i].calib);
            Serial.print("\t");
            Serial2.print(i);
            Serial2.print(": ");
            Serial2.print(line[i].calib);
            Serial2.print(" ");
        }
        Serial.println();
        Serial2.println();
        last_print = millis();
    }
}

void checkSerialPID() {
    if (!Serial2.available()) return;

    String data = Serial2.readStringUntil('\n');
    data.trim();

    if (data.startsWith("PID:")) {
        String values = data.substring(4);
        
        int c1 = values.indexOf(',');
        int c2 = values.indexOf(',', c1 + 1);
        int c3 = values.indexOf(',', c2 + 1);

        if (c1 > 0 && c2 > c1 && c3 > c2) {
            float newKp = values.substring(0, c1).toFloat();
            float newKi = values.substring(c1 + 1, c2).toFloat();
            float newKd = values.substring(c2 + 1, c3).toFloat();
            int newDt   = values.substring(c3 + 1).toInt();

            regulator.Kp = newKp;
            regulator.Ki = newKi;
            regulator.Kd = newKd;
            
            if (newDt > 0) {
                regulator.setDt(newDt); // Обновляем период работы таймера ПИД в мс
            }

            // Подтверждение в Serial2
            Serial2.print("OK -> Kp: "); Serial2.print(regulator.Kp, 4);
            Serial2.print(" Ki: "); Serial2.print(regulator.Ki, 4);
            Serial2.print(" Kd: "); Serial2.print(regulator.Kd, 4);
            Serial2.print(" dt(ms): "); Serial2.println(newDt);
        }
    }
}

void ManualCalib()
{
    for (int n = 0; n < 100000; n++)
    {
        ReadRawLine();
        for (int i = 0; i < LSC; i++)
        {
            if (line[i].raw > line[i].max)
                line[i].max = line[i].raw;
            if (line[i].raw < line[i].min)
                line[i].min = line[i].raw;
        }
    }
}

void AutoCalib()
{
    Serial.println("Дописать когда будут готовы моторы");
}

void ReadCalibratedLine()
{
    ReadRawLine();
    for (int i = 0; i < LSC; i++)
    {
        line[i].calib = map(line[i].raw, line[i].min, line[i].max, 0, 1000);
        line[i].calib = constrain(line[i].calib, 0, 1000);
        if (line[i].calib >= 650)
            line[i].state = 1;
        else
            line[i].state = 0;
    }
}

static uint16_t lastPosition = SETPOINT;
uint16_t GetLinePos()
{
    ReadCalibratedLine();
    bool onLine = false;
    uint32_t avg = 0; // this is for the weighted total
    uint32_t sum = 0; // this is for the denominator, which is <= 64000

    for (uint8_t i = 0; i < 6; i++)
    {
        uint16_t value = line[i + 1].calib;
        if (value > 650)
            onLine = true;
        if (value > 100)
        {
            avg += (uint32_t)value * ((i + 1) * 1000);
            sum += value;
        }
    }
    if (!onLine)
        return lastPosition;
    lastPosition = avg / sum;
    return lastPosition;
}

void goLine()
{
    digitalWrite(STBY, is_drive);
    uint16_t position = GetLinePos();
    regulator.input = position;
    int out = regulator.getResultTimer();
    ml(constrain(motor_sp - out, -255, 255));
    mr(constrain(motor_sp + out, -255, 255));
    if (line[0].state == 1 || line[7].state == 1)
    {
        // ColorHandler();
        //forward(30);
    }
}