#pragma once
#include "../../config.h"
#include <Arduino.h>
#include <vl53lx_class.h>
#include <VL53L0X.h>

struct dist_sensor {
    int32_t dist;
};

struct all_dist {
    dist_sensor left, right, forw;
};

int32_t getLeftDist();
int32_t getForwDist();
int32_t getRightDist();
void InitDistSensors();
void printDist();
void safeZone();