#include "mpu6050.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <U8g2lib.h>
#include "pins.h"
extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
extern Adafruit_MPU6050 mpu;
extern bool mpuPresent;

float ax, ay, az, gx, gy, gz, temp;
float accOff[3] = {0,0,0}, gyroOff[3] = {0,0,0};
bool mpuCal = false;
int mpuMenuIdx = 0;

void readMPU() {
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    ax = a.acceleration.x - accOff[0];
    ay = a.acceleration.y - accOff[1];
    az = a.acceleration.z - accOff[2];
    gx = g.gyro.x - gyroOff[0];
    gy = g.gyro.y - gyroOff[1];
    gz = g.gyro.z - gyroOff[2];
    temp = t.temperature;
}

void calibrateMPU() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(25, "Calibrating...");
    u8g2.sendBuffer();
    float sa[3] = {0,0,0}, sg[3] = {0,0,0};
    sensors_event_t a, g, t;
    for(int i=0; i<50; i++) {
        mpu.getEvent(&a, &g, &t);
        sa[0] += a.acceleration.x; sa[1] += a.acceleration.y; sa[2] += a.acceleration.z;
        sg[0] += g.gyro.x; sg[1] += g.gyro.y; sg[2] += g.gyro.z;
        delay(5);
    }
    for(int i=0; i<3; i++) { accOff[i] = sa[i]/50; gyroOff[i] = sg[i]/50; }
    accOff[2] -= 9.81;
    mpuCal = true;
    u8g2.clearBuffer();
    CenteredStr(25, "Calibration Done!");
    u8g2.sendBuffer();
    delay(500);
}

void mpuSetup() {
    if(!mpuPresent) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(25, "MPU6050 Not Found!");
        u8g2.sendBuffer();
        delay(1000);
        exitModule();
        return;
    }
    mpuMenuIdx = 0;
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void mpuLoop() {
    static unsigned long lastRead = 0;
    if(millis() - lastRead > 20) { readMPU(); lastRead = millis(); }
    if(mpuMenuIdx == 4) {
        u8g2.clearBuffer();
        u8g2.drawFrame(0, 0, 128, 64);
        int axPos = 64 + (int)(ax * 2);
        int ayPos = 32 + (int)(ay * 2);
        int azPos = 32 - (int)(az * 2);
        u8g2.drawLine(64, 0, 64, 64);
        u8g2.drawLine(0, 32, 128, 32);
        u8g2.drawCircle(64, 32, 20);
        u8g2.drawDisc(axPos, ayPos, 4);
        u8g2.drawDisc(64, azPos, 3);
        u8g2.setCursor(0, 10);
        u8g2.print("Visualizer");
        u8g2.setCursor(0, 63);
        u8g2.print("BACK:Exit");
        u8g2.sendBuffer();
        if(isButtonPressed(BTN_BACK)) { exitModule(); return; }
        return;
    }
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawXBMP(56, 0, 16, 16, icon_mpu);
    u8g2.setCursor(0, 14);
    u8g2.print("MPU6050");
    u8g2.drawLine(0, 16, 128, 16);
    u8g2.setCursor(2, 26);
    u8g2.print("X:"); u8g2.print(ax, 1);
    u8g2.setCursor(2, 36);
    u8g2.print("Y:"); u8g2.print(ay, 1);
    u8g2.setCursor(2, 46);
    u8g2.print("Z:"); u8g2.print(az, 1);
    u8g2.setCursor(2, 56);
    u8g2.print("Temp: "); u8g2.print(temp, 1);
    u8g2.drawStr(0, 63, "BACK  SEL:Viz");
    u8g2.sendBuffer();
    if(isButtonPressed(BTN_BACK)) { exitModule(); return; }
    if(isButtonPressed(BTN_SELECT)) { mpuMenuIdx = 4; }
    delay(20);
}