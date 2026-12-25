#include "core/powerSave.h"
#include "core/utils.h"
#include <Arduino.h>
#include <interface.h>

#ifndef ENC_SW
#define ENC_SW 25
#endif
#ifndef ENC_CLK
#define ENC_CLK 26
#endif
#ifndef ENC_DT
#define ENC_DT 27
#endif

static int lastClkState = HIGH;
static int lastSwState  = HIGH;
static unsigned long lastSwTime  = 0;
static unsigned long lastRotTime = 0;

/***************************************************************************************
** Function name: _setup_gpio()
** Location: main.cpp
** Description:   initial setup for the device
***************************************************************************************/
void _setup_gpio() {
    pinMode(ENC_SW,  INPUT_PULLUP);
    pinMode(ENC_CLK, INPUT_PULLUP);
    pinMode(ENC_DT,  INPUT_PULLUP);

    lastClkState = digitalRead(ENC_CLK);
    lastSwState  = digitalRead(ENC_SW);

    bruceConfig.colorInverted = 1;
}

/***************************************************************************************
** Function name: _post_setup_gpio()
** Location: main.cpp
** Description:   second stage gpio setup to make a few functions work
***************************************************************************************/
void _post_setup_gpio() {
    pinMode(TFT_BL, OUTPUT);
    ledcAttach(TFT_BL, TFT_BRIGHT_FREQ, TFT_BRIGHT_Bits);
    ledcWrite(TFT_BL, 255);
}

/*********************************************************************
** Function: setBrightness
** location: settings.cpp
** set brightness value
**********************************************************************/
void _setBrightness(uint8_t brightval) {
    int dutyCycle;
    if (brightval == 100) dutyCycle = 255;
    else if (brightval == 75) dutyCycle = 130;
    else if (brightval == 50) dutyCycle = 70;
    else if (brightval == 25) dutyCycle = 20;
    else if (brightval == 0) dutyCycle = 0;
    else dutyCycle = ((brightval * 255) / 100);

    ledcWrite(TFT_BL, dutyCycle);
}

/*********************************************************************
** Function: InputHandler
** Handles the variables PrevPress, NextPress, SelPress, AnyKeyPress and EscPress
**********************************************************************/
void InputHandler(void) {
    checkPowerSaveTime();

    unsigned long now = millis();

    // 1. Вращение энкодера -> PrevPress / NextPress
    int clkState = digitalRead(ENC_CLK);
    if (clkState != lastClkState && clkState == LOW && (now - lastRotTime > 40)) {
        lastRotTime = now;
        if (!wakeUpScreen()) {
            if (digitalRead(ENC_DT) != clkState) {
                NextPress = true;
            } else {
                PrevPress = true;
            }
            AnyKeyPress = true;
        }
    }
    lastClkState = clkState;

    // 2. Нажатие кнопки энкодера -> SelPress
    int swState = digitalRead(ENC_SW);
    if (swState == LOW && lastSwState == HIGH && (now - lastSwTime > 200)) {
        lastSwTime = now;
        if (!wakeUpScreen()) {
            SelPress = true;
            AnyKeyPress = true;
        }
    }
    lastSwState = swState;
}

/*********************************************************************
** Function: powerOff
** location: mykeyboard.cpp
** Turns off the device (or try to)
**********************************************************************/
void powerOff() {
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_25, LOW);
    esp_deep_sleep_start();
}

/*********************************************************************
** Function: checkReboot
** location: mykeyboard.cpp
** Btn logic to turn off the device (name is odd btw)
**********************************************************************/
void checkReboot() {}