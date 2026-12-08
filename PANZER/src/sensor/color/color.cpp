#include "color.h"
#include "../../motors/motors.h"
#include "../../dop_dunc/buz.h"

static Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_4X);
static Adafruit_TCS34725 tcs2 = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_2_4MS, TCS34725_GAIN_4X);

static col_sens color_sensor;

static void classify(color &c)
{
  float sum = (float)c.r + c.g + c.b;
  if (sum < 1.0f)
  { // темнота/датчик не отвечает — цвет не определён
    c.curr_color = 0;
    return;
  }
  float Gproc = c.g / sum * 100;
  float Rproc = c.r / sum * 100;
  if (Gproc >= 45)
  {
    // Зелёный
    c.curr_color = 1;
  }
  else if (Rproc >= 55)
  {
    // Красный
    c.curr_color = 2;
  }
  else
    c.curr_color = 0;
}

void normalize_col()
{
  classify(color_sensor.left);
  classify(color_sensor.right);
}

void readColor()
{
  uint16_t c;
  tcs.getRawData(&color_sensor.left.r, &color_sensor.left.g, &color_sensor.left.b, &c);
  tcs2.getRawData(&color_sensor.right.r, &color_sensor.right.g, &color_sensor.right.b, &c);
  normalize_col();
}

// Левый датчик — на Wire (GP4/GP5), правый — на Wire1 (GP6/GP7).
void InitColor()
{
  Wire.setSCL(5);
  Wire.setSDA(4);
  Wire.begin();

  Wire1.setSCL(7);
  Wire1.setSDA(6);
  Wire1.begin();

  if (!tcs.begin(TCS34725_ADDRESS, &Wire))
  {
    Serial.println("Левый датчик цвета не найден!");
    for (int i = 0; i < 3; i++)
    {
      buz_pic(50);
      delay(50);
    }
  }
  else
    Serial.println("Левый датчик цвета найден");

  if (!tcs2.begin(TCS34725_ADDRESS, &Wire1))
  {
    Serial.println("Правый датчик цвета не найден!");
    for (int i = 0; i < 3; i++)
    {
      buz_pic(50);
      delay(50);
    }
  }
  else
    Serial.println("Правый датчик цвета найден");
}

void ColorHandler()
{
  Serial.println("Цвет");
  //PrintColor();
  readColor();

  if (color_sensor.left.curr_color == 2 || color_sensor.right.curr_color == 2)
  {
    Serial2.print("Стоп\n");
    ml(0);
    mr(0);
    for (int i = 0; i < 4; i++)
    {
      buz_pic(30);
      delay(970);
    }
    buz_pic(500);
    while (true)
    {
    }
  }

  if (color_sensor.left.curr_color == 1 && color_sensor.right.curr_color == 1){
    Serial2.print("Разворот\n");
    left(180);
  }
  if (color_sensor.left.curr_color == 1 && color_sensor.right.curr_color == 0)
  {
    Serial2.print("Лево\n");
    forward(40);
    left(90);
  }
  if (color_sensor.left.curr_color == 0 && color_sensor.right.curr_color == 1)
  {
    Serial2.print("Право\n");
    forward(40);
    right(90);
  }
}

static uint64_t last_print = millis();
void PrintColor()
{
  if (millis() - last_print >= 50)
  {
    last_print = millis();
    readColor();
    if (color_sensor.right.curr_color == 1)
    {
      Serial.print("G");
      Serial.print("\t");
      Serial2.print("G");
      Serial2.print(" ");
    }
    if (color_sensor.right.curr_color == 2)
    {
      Serial.print("R");
      Serial.print("\t");
      Serial2.print("R");
      Serial2.print(" ");
    }
    if (color_sensor.right.curr_color == 0)
    {
      Serial.print("N");
      Serial.print("\t");
      Serial2.print("N");
      Serial2.print(" ");
    }
    if (color_sensor.left.curr_color == 1)
    {
      Serial.print("G");
      Serial.print("\t");
      Serial2.print("G");
      Serial2.print(" ");
    }
    if (color_sensor.left.curr_color == 2)
    {
      Serial.print("R");
      Serial.print("\t");
      Serial2.print("R");
      Serial2.print(" ");
    }
    if (color_sensor.left.curr_color == 0)
    {
      Serial.print("N");
      Serial.print("\t");
      Serial2.print("N");
      Serial2.print(" ");
    }
    Serial.println();
    Serial2.println();
  }
}