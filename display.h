#pragma once

#ifndef MENU_OPTION_H
#define MENU_OPTION_H
extern "C" {
    #include "ssd1306.h"
    #include "font.h"
}
#include "hardware/watchdog.h"
#include <string>
#include <vector>
#include <functional>
#include "hardware/flash.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/timer.h"
#include "hardware/i2c.h"
#include "pico/time.h"
#include "hardware/uart.h"
#include "hardware/pwm.h"
#include "hardware/sync.h"
#include "hardware/adc.h"
#include "pico/bootrom.h"
#include "pico/multicore.h"
#include "git_version.h"
#include "chars.h"
#include "pico/critical_section.h"


extern ssd1306_t disp;

extern int speed;
extern int tone;
extern int mute;
extern bool USBMode[3];
extern int keyerMode;
extern bool reverse;
extern bool dumbMIDI;
extern int weight;
extern bool radio;
extern int highScore;
extern int speedMin;
extern int speedMax;

extern int screen;

extern int selected_item;
extern int clicked_item;

void keyer();

extern float minDit;
extern float ditDahThreshold;
extern float maxDah;

extern int nextdraw;

extern critical_section_t decode_cs;

extern std::string decode;

extern void (*running)();

extern int offset;

void setSpeed(int x);
void setTone(int x);
void setKeyerMode(int x);
void setWeight(int x);

void drawMain();
void drawMenu();
void drawFlashMode();
void drawInfo();
void reset(bool screen);
void loadSettings();
void saveSettings();
void print(std::string str);



void game();

#define MODE_CDC_SERIAL  0
#define MODE_HID 1
#define MODE_MIDI 2

#define FLASH_TARGET_OFFSET (2 * 1024 * 1024 - FLASH_SECTOR_SIZE)
typedef struct __attribute__((aligned(FLASH_PAGE_SIZE))) {
    int speed;
    int tone;
    int mute;
    int keyerMode;
    bool USBMode[3];
    bool dumbMIDI;
    bool reverse;
    int highScore;
    int weight;
    bool radio;
    int speedMin;
    int speedMax;
} settings;

extern settings options;

class MenuOption {
public:

    MenuOption(std::string nameStr, std::string f, int val, int defaultVal, int maxVal, int minVal, std::function<void(MenuOption&)> inc, std::function<void(MenuOption&)> dec, std::function<void(MenuOption&)> app, std::function<void(MenuOption&)> load) :
        name(nameStr), format(f), value(val), incVal(inc), defaultvalue(defaultVal), decVal(dec), appVal(app), loadVal(load), maxValue(maxVal), minValue(minVal), useValue(true) {
    }

    MenuOption(std::string nameStr, std::vector<std::string> strArr, int val, int defaultVal, std::function<void(MenuOption&)> inc, std::function<void(MenuOption&)> dec, std::function<void(MenuOption&)> app, std::function<void(MenuOption&)> load) :
        name(nameStr), arr(strArr), defaultvalue(defaultVal), incVal(inc), decVal(dec), appVal(app), loadVal(load), useValueIndex(true) {
        if (val >= 0 && val < arr.size()) {
            valueIndex = val;
        }
    }

    MenuOption(std::string nameStr, int val, int defaultVal, std::function<void(MenuOption&)> act, std::function<void(MenuOption&)> load) :
        name(nameStr), value(val), defaultvalue(defaultVal), action(act), loadVal(load), useBool(true) {

    }

    MenuOption(std::string nameStr, std::function<void(MenuOption&)> act) :
        name(nameStr), action(act), useAction(true) {
    }

    std::string name = "Option";
    std::string format = "{}";
    bool useValue = false;
    bool useValueIndex = false;
    bool useBool = false;
    bool useAction = false;
    uint32_t valueIndex = 0;
    std::vector<std::string> arr;
    int value;
    int defaultvalue;
    int maxValue;
    int minValue = 0;
    std::function<void(MenuOption&)> incVal = [](MenuOption& self) {};
    std::function<void(MenuOption&)> decVal = [](MenuOption& self) {};
    std::function<void(MenuOption&)> appVal = [](MenuOption& self) {};
    std::function<void(MenuOption&)> loadVal = [](MenuOption& self) {};
    std::function<void(MenuOption&)> action = [](MenuOption& self) {};
    void turnL() {
        decVal(*this);
    }
    void turnR() {
        incVal(*this);
    }
    void click() {
        appVal(*this);
    }
    void load() {
        loadVal(*this);
    }
    void select() {
        action(*this);
    }
    void reset() {
        if (useValue || useBool) {
            if (value != defaultvalue) {
                value = defaultvalue;
                click();
            }
        } else if (useValueIndex) {
            if (valueIndex != defaultvalue) {
                valueIndex = defaultvalue;
                click();
            }
        }
    }
};


extern std::vector<MenuOption> optionList;

#endif