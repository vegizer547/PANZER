#include "distance.h"
#include "../../line/line.h"
#include "../../motors/motors.h"

static VL53LX sensor(&Wire, -1);
static VL53L0X sensorL;
static VL53L0X sensorR;

static all_dist dist_sensors;

static bool sensorLReady = false;
static bool sensorRReady = false;
static bool sensorFReady = false;

void readForwDistance()
{
    if (!sensorFReady) return;

    VL53LX_MultiRangingData_t data;
    uint8_t ready = 0;

    sensor.VL53LX_GetMeasurementDataReady(&ready);

    if (ready)
    {
        sensor.VL53LX_GetMultiRangingData(&data);

        int32_t result = -1;
        if (data.NumberOfObjectsFound > 0)
        {
            result = data.RangeData[0].RangeMilliMeter;
        }

        sensor.VL53LX_ClearInterruptAndStartMeasurement();
        dist_sensors.forw.dist = result;
    }
}

void readLeftDistance()
{
    if (!sensorLReady) return;

    int distance = sensorL.readRangeContinuousMillimeters();

    if (sensorL.timeoutOccurred())
    {
        return;
    }

    dist_sensors.left.dist = distance;
}

void readRightDistance()
{
    if (!sensorRReady) return;

    int distance = sensorR.readRangeContinuousMillimeters();

    if (sensorR.timeoutOccurred())
    {
        return;
    }

    dist_sensors.right.dist = distance;
}

int32_t getForwDist()
{
    readForwDistance();
    return dist_sensors.forw.dist;
}

int32_t getRightDist()
{
    readRightDistance();
    return dist_sensors.right.dist;
}

int32_t getLeftDist()
{
    readLeftDistance();
    return dist_sensors.left.dist;
}

// Инициализация VL53L0X: чип включён (XSHUT=1), setAddress пишет новый
// адрес по дефолтному 0x29, init() проверяет ID уже на новом адресе.
// Ретраи ограничены, чтобы при мёртвом чипе не висеть вечно.
static bool initVL53L0X(VL53L0X &sensor, uint8_t xshut, uint8_t newAddr)
{
    digitalWrite(xshut, 1);
    delay(50);

    sensor.setBus(&Wire);
    sensor.setTimeout(250);
    sensor.setAddress(newAddr);
    delay(10);

    for (int i = 0; i < 5; i++)
    {
        if (sensor.init())
        {
            return true;
        }
        delay(100);
    }
    return false;
}

void InitDistSensors()
{
    measurement_time *= 1000;

    // Wire инициализируется ДО обращений к шине — иначе setAddress/init
    // проходят «в пустоту» и чипы не отвечают.
    Wire.setSCL(5);
    Wire.setSDA(4);
    Wire.begin();

    // Все ToF в shutdown, чтобы переадресовать каждый со своего 0x29.
    digitalWrite(XSHUTL, 0);
    digitalWrite(XSHUTR, 0);
    digitalWrite(XSHUTM, 0);
    delay(50);

    sensorLReady = initVL53L0X(sensorL, XSHUTL, 0x31);
    if (sensorLReady) delay(300);

    sensorRReady = initVL53L0X(sensorR, XSHUTR, 0x32);

    // Передний VL53LX: включаем и переадресовываем ОДИН раз.
    // WaitDeviceBooted() до смены адреса полезет в шину на дефолтном 0x29,
    // поэтому сначала меняем адрес, а ждём boot уже на новом (0x30).
    digitalWrite(XSHUTM, 1);
    delay(50);
    if (sensor.VL53LX_SetDeviceAddress(0x30 << 1) == 0)
    {
        sensor.VL53LX_WaitDeviceBooted();
        sensor.VL53LX_DataInit();
        sensorFReady = true;
    }

    delay(100);
    if (sensorLReady) sensorL.startContinuous();
    if (sensorRReady) sensorR.startContinuous();
    if (sensorFReady) sensor.VL53LX_StartMeasurement();
    delay(100);
}

void printDist()
{
    uint32_t left = getLeftDist();
    uint32_t forw = getForwDist();
    uint32_t right = getRightDist();
    Serial.print(left);
    Serial.print("\t");
    Serial.print(forw);
    Serial.print("\t");
    Serial.print(right);
    Serial.print("\n");
    Serial2.print(left);
    Serial2.print(" ");
    Serial2.print(forw);
    Serial2.print(" ");
    Serial2.print(right);
    Serial2.print("\n");
}

// Движение по стене (перенос korobkaPro из старой версии).
void safeZone()
{
    int sr = 0;
    GyverPID stenka(0.8, 0.04, 0.1, 5);  // Добавил немного D (0.3) для плавности //1.2, 0.05, 0.3, 10
    stenka.setDirection(REVERSE);
    stenka.setLimits(-80, 80);
    float filtered_rasst = 200;  // Начальное значение фильтра равно уставке
    stenka.setpoint = filtered_rasst;

    // Определяем, с какой стороны стена: берём ту, что ближе
    char datchik = (getRightDist() < getLeftDist()) ? 'R' : 'L';

    while (true) {
        digitalWrite(STBY, is_drive);
        ReadCalibratedLine();
        long current_sr = 0;
        for (int i = 0; i < 8; i++) current_sr += GetLine()[i].calib;
        current_sr /= 8;
        if (current_sr > 795) break;

        int raw_rasst = (datchik == 'L') ? getLeftDist() : getRightDist();

        // 1. Сначала проверяем: потеряли ли мы стену?
        if (raw_rasst == -1 || raw_rasst >= 1000) {
            ml(0);
            mr(0);
            if (datchik == 'L') {
                right(5);
            } else {
                left(5);
            }
            forward(50);  // Проезжаем чуть вперед, чтобы выехать за угол
            if (datchik == 'L') {
                left(30);
            } else {
                right(30);
            }
            break;  // Мгновенно выходим из цикла движения по стене!
        }

        // 2. Если стена на месте, выполняем обычное ПИД-регулирование
        if (raw_rasst < 1000) {  // Здесь raw_rasst гарантированно не равен -1
            filtered_rasst += (raw_rasst - filtered_rasst) * 0.5;
            stenka.input = filtered_rasst;
            int out = stenka.getResultTimer();

            if (abs(filtered_rasst - stenka.setpoint) < 15) out = 0;

            if (datchik == 'L') {
                ml(constrain(motor_sp - out, -255, 255));
                mr(constrain(motor_sp + out, -255, 255));
            } else {
                ml(constrain(motor_sp + out, -255, 255));
                mr(constrain(motor_sp - out, -255, 255));
            }
        }
    }
    ml(0);
    mr(0);
    delay(300);
    forward(20);
}