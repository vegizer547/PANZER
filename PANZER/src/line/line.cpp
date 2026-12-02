#include "line.h"
#include "../motors/motors.h"

static line_data line[12];

void ReadRawLine()
{
    for (int a = 0; a <= 7; a++)
    {
        for (int i = 0; i <= 3; i++)
            digitalWrite(0 + i, bitRead(a, i));
        line[a].raw = analogRead(26);
    }
}

void Print_MAX_MIN_Line()
{
    for (int i = 0; i < 8; i++)
    {
        Serial.print(line[i].min);
        Serial.print("   ");
    }
    Serial.println();
    for (int i = 0; i < 8; i++)
    {
        Serial.print(line[i].max);
        Serial.print("   ");
    }
    Serial.println();
}

void PrintLineData()
{
    for (int i = 0; i < 8; i++)
    {
        Serial.print(i);
        Serial.print(": ");
        Serial.print(line[i].calib);
        Serial.print("   ");
    }
    Serial.println();
}

void ManualCalib()
{
    for (int n = 0; n < 100000; n++)
    {
        ReadRawLine();
        for (int i = 0; i < 8; i++)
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
    for (int i = 0; i < 8; i++)
    {
        line[i].calib = map(line[i].raw, line[i].min, line[i].max, 0, 1000);
        line[i].calib = constrain(line[i].calib, 0, 1000);
        if (line[i].calib >= 600)
            line[i].state = 1;
        else
            line[i].state = 0;
    }
}

static uint16_t lastPosition = 2500;
uint16_t GetLinePos()
{
    ReadCalibratedLine();
    bool onLine = false;
    uint32_t avg = 0; // this is for the weighted total
    uint32_t sum = 0; // this is for the denominator, which is <= 64000

    for (uint8_t i = 0; i < 4; i++)
    {
        uint16_t value = line[i + 2].calib;
        if (value > 800)
            onLine = true;
        if (value > 400)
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
        forward(30);
    }
}