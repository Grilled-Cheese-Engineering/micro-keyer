#include <iostream>
#include "sstream"
#include <format>
#include <string_view>
#include "display.h"

#include "rotary.h"


#include "bsp/board_api.h"
#include "tusb.h"

#include "usb_descriptors.h"

critical_section_t hw_cs;
critical_section_t midi_cs;
critical_section_t decode_cs;
critical_section_t elements_cs;

alarm_pool_t* alarmPool = nullptr;

std::optional<Encoder> rot = std::nullopt;
void gpio_callback(uint gpio, uint32_t events);

int dit_state;
int dah_state;

int last = -1;
int curent = -1;
int next = -1;

int lastPressed = -1;

float minDit = 0.4;
float ditDahThreshold = 2.4;
float maxDah = 6;

int speed;
int tone;
int mute;


int level;
int currentLevel = 0;
int basetime;
int weight;

int keyerMode;
bool USBMode[3];
bool radio;

bool dumbMIDI;

bool reverse;

bool rotlock = false;
bool swlock = false;
bool cllock = false;
std::string str;

std::vector<int> elements;
uint32_t lastChar = 0;
uint32_t straightChar = 0;
uint32_t rotPress = 0;

bool recordMode = false;
std::vector<int> recordArr;
bool hasSpace = true;
bool recordLock = false;
bool usbState = false;
uint8_t keycode[6] = { 0 };

uint8_t msg[4] = { 0,0,0,0 };

int selected_item = -1;
int clicked_item = -1;

std::string decode;

std::vector<MenuOption> optionList;

settings options;

std::string playbackStr;

float voltage;

int nextdraw = -1;

bool lastDit = false;
bool lastDah = false;

void playStr();

bool dispbuf[128][64] = { 0 };

bool wk1mode = false;
bool wk2mode = false;
bool wk3mode = true;
int speedMin;
int speedMax;

bool serialDebug = true;

bool pause = false;

int lastKeyMode;
bool midiqueue = false;
bool needSave = false;
bool startGame = false;


std::string decodeChar(std::vector<int> el) {
    std::stringstream stream;
    bool match = true;
    for (int i = 0; i < chars.size(); i++) {
        if (chars.at(i).size() == el.size()) {
            for (int x = 0; x < el.size(); x++) {
                if (el.at(x) != chars.at(i).at(x)) {
                    match = false;
                    break;
                }
            }
        } else {
            match = false;
        }
        if (match) {
            stream << strs.at(i);
            return stream.str();
        }
        match = true;
    }
    return "_";
}

void sendKey(std::string s) {
    if (tud_suspended()) {
        tud_remote_wakeup();
    }
    if (s == " ") {
        keycode[0] = HID_KEY_SPACE;
    } else {
        uint8_t conv_table[128][2] = { HID_ASCII_TO_KEYCODE };
        keycode[0] = conv_table[(int)*s.c_str()][1];
    }
}

int getElementSize() {
    critical_section_enter_blocking(&elements_cs);
    int x = elements.size();
    critical_section_exit(&elements_cs);
    return x;
}

void key(bool x) {
    if (x) {
        critical_section_enter_blocking(&hw_cs);
        currentLevel = level;
        if (!mute) {
            pwm_set_gpio_level(pwm_pin, level);
        }
        critical_section_exit(&hw_cs);

        if (radio) {
            gpio_pull_up(radio_pin);
        }
        if (USBMode[2] && !dumbMIDI) {
            critical_section_enter_blocking(&midi_cs);
            msg[0] = 0x09; // Note On - Channel 1
            msg[1] = 0x90; // Note Number
            msg[2] = 2;
            msg[3] = 0x7F; // Velocity
            midiqueue = true;
            critical_section_exit(&midi_cs);
        }
    } else {
        critical_section_enter_blocking(&hw_cs);
        currentLevel = 0;
        pwm_set_gpio_level(pwm_pin, 0);
        critical_section_exit(&hw_cs);

        if (radio) {
            gpio_pull_down(radio_pin);
        }
        if (USBMode[2] && !dumbMIDI) {
            critical_section_enter_blocking(&midi_cs);
            msg[0] = 0x08; // Note Off - Channel 1
            msg[1] = 0x80; // Note Number
            msg[2] = 2;
            msg[3] = 0x0; // Velocity
            midiqueue = true;
            critical_section_exit(&midi_cs);
        }
    }
}

int64_t coolDown(alarm_id_t id, void* user_data) {
    curent = -1;
    return 0;
}

int64_t turnOff(alarm_id_t id, void* user_data) {
    key(false);

    lastChar = to_ms_since_boot(get_absolute_time());

    critical_section_enter_blocking(&elements_cs);
    elements.push_back(*((int*)user_data));
    critical_section_exit(&elements_cs);
    if (recordMode) {
        recordArr.push_back(*((int*)user_data));
    }

    return 0;
}

void doDit(int t, int w) {
    key(true);
    alarm_pool_add_alarm_in_ms(alarmPool, (uint32_t)(((w) / 50.0f) * (t)), *turnOff, (void*)&dit, false);
    alarm_pool_add_alarm_in_ms(alarmPool, t * 2, *coolDown, (void*)&dit, false);
    hasSpace = false;
    curent = dit;
    last = dit;
}

void doDah(int t, int w) {
    key(true);
    alarm_pool_add_alarm_in_ms(alarmPool, (uint32_t)(((w) / 50.0f) * (t * 3)), *turnOff, (void*)&dah, false);
    alarm_pool_add_alarm_in_ms(alarmPool, t * 4, *coolDown, (void*)&dah, false);
    hasSpace = false;
    curent = dah;
    last = dah;
}

int main() {
    critical_section_init(&hw_cs);
    critical_section_init(&midi_cs);
    critical_section_init(&decode_cs);
    critical_section_init(&elements_cs);

    stdio_init_all();
    board_init();
    tusb_init();
    adc_init();
    loadSettings();
    uart_init(uart0, 115200);
    gpio_set_function(uart_tx_pin, GPIO_FUNC_UART);
    gpio_set_function(uart_rx_pin, GPIO_FUNC_UART);

    if (tone <= 0) {
        tone = defTone;
        saveSettings();

    }

    gpio_set_function(pwm_pin, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(pwm_pin);
    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv_int_frac(&config, 125, 0);
    pwm_config_set_wrap(&config, (125000000 / 125) / tone);
    pwm_init(slice_num, &config, true);
    if (!mute) {
        pwm_set_gpio_level(pwm_pin, level);
        sleep_ms(100);
    }
    pwm_set_gpio_level(pwm_pin, 0);



    adc_gpio_init(batt_adc_pin);
    adc_select_input(3);

    voltage = (adc_read() * 2) * (3.3f / (1 << 12));


    gpio_init(batt_adc_en_pin);
    gpio_set_dir(batt_adc_en_pin, GPIO_IN);
    gpio_pull_down(batt_adc_en_pin);

    gpio_init(dit_pin);
    gpio_set_dir(dit_pin, GPIO_IN);
    gpio_pull_up(dit_pin);

    gpio_init(dah_pin);
    gpio_set_dir(dah_pin, GPIO_IN);
    gpio_pull_up(dah_pin);

    gpio_init(radio_pin);
    gpio_set_dir(radio_pin, GPIO_IN);
    gpio_pull_down(radio_pin);

    gpio_init(rot_a);
    gpio_set_dir(rot_a, GPIO_IN);
    gpio_pull_up(rot_a);

    gpio_init(rot_b);
    gpio_set_dir(rot_b, GPIO_IN);
    gpio_pull_up(rot_b);

    gpio_init(rot_sw);
    gpio_set_dir(rot_sw, GPIO_IN);
    gpio_pull_up(rot_sw);

    i2c_init(I2C_PORT, 400 * 1000);

    gpio_set_function(display_sda, GPIO_FUNC_I2C);
    gpio_set_function(display_scl, GPIO_FUNC_I2C);
    gpio_pull_up(display_sda);
    gpio_pull_up(display_scl);

    disp.external_vcc = false;
    ssd1306_init(&disp, 128, 64, 0x3C, I2C_PORT);
    drawMain();



    optionList.push_back(MenuOption("<- Back",
        [](MenuOption& self) {clicked_item = -1; selected_item = -1; drawMain();}
    ));

    optionList.push_back(MenuOption("Speed", "{} WPM", speed, defSpeed, speedMax, speedMin,
        [](MenuOption& self) {self.value += 1; setSpeed(self.value);},
        [](MenuOption& self) {if (self.value > 1) { self.value -= 1; setSpeed(self.value); }},
        [](MenuOption& self) {setSpeed(self.value);},
        [](MenuOption& self) {self.value = speed;}
    ));


    optionList.push_back(MenuOption("Tone", "{} Hz", tone, defTone, 4000, 0,
        [](MenuOption& self) {self.value += 10; setTone(self.value);},
        [](MenuOption& self) {if (self.value > 10) { self.value -= 10; setTone(self.value); }},
        [](MenuOption& self) {setTone(self.value);},
        [](MenuOption& self) {self.value = tone;}

    ));

    optionList.push_back(MenuOption("Mode", std::vector<std::string>{"Iambic A", "Iambic B", "Ultimatic", "Straight key", "Bug Emu"}, keyerMode, defKeyerMode,
        [](MenuOption& self) {if (self.valueIndex < 4) { self.valueIndex++; setKeyerMode(self.valueIndex); }},
        [](MenuOption& self) {if (self.valueIndex > 0) { self.valueIndex--; setKeyerMode(self.valueIndex); }},
        [](MenuOption& self) {setKeyerMode(self.valueIndex);},
        [](MenuOption& self) {self.valueIndex = keyerMode;}
    ));

    optionList.push_back(MenuOption("Reverse", reverse, defReverse,
        [](MenuOption& self) {
            self.value = !self.value; reverse = self.value; if (self.value) { dit_pin = 27;dah_pin = 26; } else { dit_pin = 26;dah_pin = 27; }needSave = true;
        },
        [](MenuOption& self) {self.value = reverse;}
    ));

    optionList.push_back(MenuOption("Weight", "{}", weight, defWeight, 90, 10,
        [](MenuOption& self) {if (self.value < self.maxValue) { self.value++; setWeight(self.value); }},
        [](MenuOption& self) {if (self.value > self.minValue) { self.value--; setWeight(self.value); }},
        [](MenuOption& self) {setWeight(self.value);},
        [](MenuOption& self) {self.value = weight;}

    ));

    optionList.push_back(MenuOption("Radio", radio, defRadio,
        [](MenuOption& self) {self.value = !self.value; radio = self.value; setTone(tone);},
        [](MenuOption& self) {self.value = radio;}
    ));

    optionList.push_back(MenuOption("Mute", mute, defMute,
        [](MenuOption& self) {self.value = !self.value; mute = self.value; setTone(tone);},
        [](MenuOption& self) {self.value = mute;}
    ));

    optionList.push_back(MenuOption("Serial", USBMode[0], defUSBMode0,
        [](MenuOption& self) {self.value = !self.value; USBMode[0] = self.value; needSave = true;},
        [](MenuOption& self) {self.value = USBMode[0];}
    ));

    optionList.push_back(MenuOption("HID", USBMode[1], defUSBMode1,
        [](MenuOption& self) {self.value = !self.value; USBMode[1] = self.value; needSave = true;},
        [](MenuOption& self) {self.value = USBMode[1];}
    ));

    optionList.push_back(MenuOption("MIDI", USBMode[2], defUSBMode2,
        [](MenuOption& self) {self.value = !self.value; USBMode[2] = self.value; needSave = true;},
        [](MenuOption& self) {self.value = USBMode[2];}
    ));

    optionList.push_back(MenuOption("Dumb MIDI", dumbMIDI, defDumbMIDI,
        [](MenuOption& self) {self.value = !self.value; dumbMIDI = self.value; needSave = true;},
        [](MenuOption& self) {self.value = dumbMIDI;}
    ));

    optionList.push_back(MenuOption("Reset Settings    ->",
        [](MenuOption& self) {reset(true);for (int i = 0; i < optionList.size(); i++) { optionList.at(i).load(); } selected_item = -1; clicked_item = -1; setSpeed(speed); setTone(tone); drawMain();}
    ));

    optionList.push_back(MenuOption("About             ->",
        [](MenuOption& self) {drawInfo();}
    ));

    optionList.push_back(MenuOption("Flash Firmware    ->",
        [](MenuOption& self) {drawFlashMode(); reset_usb_boot(0, 0);}
    ));

    rot.emplace(Encoder(rot_b, rot_a, []() {
        if (selected_item == -1) {
            if (speed > 1) {
                setSpeed(speed - 1);
                nextdraw = 1;
            }
        } else {
            if (clicked_item > -1) {
                optionList.at(clicked_item).turnL();
            } else {
                if (selected_item > 0) {
                    selected_item--;
                    print(std::format("selected {} clicked {}\n", selected_item, clicked_item));
                }
            }
            nextdraw = 2;
        }
        }, []() {
            if (selected_item == -1) {
                setSpeed(speed + 1);
                nextdraw = 1;
            } else {
                if (clicked_item > -1) {
                    optionList.at(clicked_item).turnR();
                } else {
                    if (selected_item < optionList.size() - 1) {
                        selected_item++;
                        print(std::format("selected {} clicked {}\n", selected_item, clicked_item));
                    }
                }
                nextdraw = 2;
            }
            }, &gpio_callback));

        gpio_set_irq_enabled_with_callback(rot_a, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &gpio_callback);
        gpio_set_irq_enabled_with_callback(rot_b, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, &gpio_callback);

        dit_state = !gpio_get(dit_pin);
        dah_state = !gpio_get(dah_pin);

        multicore_launch_core1(keyer);
        while (true) {

            tud_task();
            critical_section_enter_blocking(&midi_cs);
            if (midiqueue) {
                uint8_t local_msg[4];
                memcpy(local_msg, msg, sizeof(local_msg));
                memset(msg, 0, sizeof(msg));
                midiqueue = false;
                critical_section_exit(&midi_cs);

                tud_midi_n_stream_write(0, 0, local_msg, 4);
            } else {
                critical_section_exit(&midi_cs);
            }
            if (needSave) {
                saveSettings();
                needSave = false;
            }


            if (nextdraw == 1) {
                nextdraw = 0;
                drawMain();
            } else if (nextdraw == 2) {
                nextdraw = 0;
                drawMenu();
            }
            if (playbackStr.length() > 0) {
                playStr();
            }


            if (!swlock && !gpio_get(rot_sw)) {
                swlock = true;
                rotPress = to_ms_since_boot(get_absolute_time());
                cllock = false;
            }

            if (swlock && gpio_get(rot_sw)) {
                swlock = false;
                if (!cllock) {
                    if (selected_item == -1) {
                        selected_item = 1;
                        print(std::format("selected {} clicked {}\n", selected_item, clicked_item));
                        for (int i = 0; i < optionList.size(); i++) {
                            optionList.at(i).load();
                        }
                        drawMenu();
                    } else {
                        if (clicked_item != -1) {
                            clicked_item = -1;
                            optionList.at(selected_item).click();
                            print(std::format("save\n"));
                            needSave = true;

                            drawMenu();
                        } else {
                            if (optionList.at(selected_item).useBool) {
                                optionList.at(selected_item).select();
                                drawMenu();
                            } else if (optionList.at(selected_item).useAction) {
                                optionList.at(selected_item).select();
                            } else {
                                clicked_item = selected_item;
                                drawMenu();
                            }


                        }
                        print(std::format("selected {} clicked {}\n", selected_item, clicked_item));
                    }
                }

            }
            if (swlock && !gpio_get(rot_sw) && to_ms_since_boot(get_absolute_time()) - rotPress > 4000) {
                pause = false;
                startGame = true;
                while (startGame) {
                    continue;
                }
                multicore_reset_core1();

                game();

            }
            if (swlock && !gpio_get(rot_sw) && to_ms_since_boot(get_absolute_time()) - rotPress > 1000 && !cllock) {
                if (selected_item != -1) {
                    cllock = true;
                    if (optionList.at(selected_item).name == "Tone") {
                        critical_section_enter_blocking(&hw_cs);
                    }
                    optionList.at(selected_item).reset();
                    if (optionList.at(selected_item).name == "Tone") {
                        critical_section_exit(&hw_cs);
                    }
                    drawMenu();
                } else {
                    cllock = true;
                    critical_section_enter_blocking(&decode_cs);
                    decode = "";
                    critical_section_exit(&decode_cs);

                    drawMain();
                }
            }
            if (USBMode[1]) {
                if (tud_hid_ready()) {
                    if (!usbState && keycode[0] > 0) {
                        tud_hid_keyboard_report(REPORT_ID_KEYBOARD, 0, keycode);
                        usbState = true;
                    } else if (usbState) {

                        keycode[0] = 0;
                        tud_hid_keyboard_report(REPORT_ID_KEYBOARD, 0, keycode);
                        usbState = false;
                    }
                }
            }
        }
}

void keyer() {
    flash_safe_execute_core_init();
    alarmPool = alarm_pool_create_with_unused_hardware_alarm(16);
    pwm_set_gpio_level(pwm_pin, 0);
    last = -1;
    curent = -1;
    next = -1;
    lastPressed = -1;
    int bTime = basetime;
    int bWeight = weight;
    lastKeyMode = keyerMode;
    lastDit = dit_state;
    lastDah = dah_state;
    while (true) {
        while (pause) {
            continue;
        }
        if (startGame) {
            startGame = false;
            while (true) { continue; }
        }
        if (keyerMode != lastKeyMode) {
            pwm_set_gpio_level(pwm_pin, 0);
            last = -1;
            curent = -1;
            next = -1;
            lastPressed = -1;
            lastKeyMode = keyerMode;
            alarm_pool_destroy(alarmPool);
            alarmPool = alarm_pool_create_with_unused_hardware_alarm(16);

        }

        bTime = basetime;
        bWeight = weight;

        dit_state = !gpio_get(dit_pin);
        dah_state = !gpio_get(dah_pin);
        if (USBMode[2] && dumbMIDI) {
            critical_section_enter_blocking(&midi_cs);
            if (dit_state && !lastDit) {
                msg[0] = 0x09;
                msg[1] = 0x90;
                msg[2] = 0;
                msg[3] = 0x7F;
                midiqueue = true;
            } else if (!dit_state && lastDit) {
                msg[0] = 0x08;
                msg[1] = 0x80;
                msg[2] = 0;
                msg[3] = 0x0;
                midiqueue = true;
            } else if (dah_state && !lastDah) {
                msg[0] = 0x09;
                msg[1] = 0x90;
                msg[2] = 1;
                msg[3] = 0x7F;
                midiqueue = true;
            } else if (!dah_state && lastDah) {
                msg[0] = 0x08;
                msg[1] = 0x80;
                msg[2] = 1;
                msg[3] = 0x0;
                midiqueue = true;
            }
            lastDit = dit_state;

            lastDah = dah_state;
            critical_section_exit(&midi_cs);
        } else {
            switch (keyerMode) {
            case 3:
                if (curent != 1 && (dit_state || dah_state)) {
                    key(true);
                    straightChar = to_ms_since_boot(get_absolute_time());
                    curent = 1;
                    hasSpace = false;
                } else if (curent == 1 && !dit_state && !dah_state && to_ms_since_boot(get_absolute_time()) - straightChar > 20) {
                    key(false);
                    print(std::format("\n{}", (to_ms_since_boot(get_absolute_time()) - straightChar)));
                    critical_section_enter_blocking(&elements_cs);
                    if (to_ms_since_boot(get_absolute_time()) - straightChar > bTime * minDit && to_ms_since_boot(get_absolute_time()) - straightChar < bTime * ditDahThreshold) {
                        elements.push_back(dit);
                    } else if (to_ms_since_boot(get_absolute_time()) - straightChar > bTime * ditDahThreshold && to_ms_since_boot(get_absolute_time()) - straightChar < bTime * maxDah) {
                        elements.push_back(dah);
                    }
                    critical_section_exit(&elements_cs);
                    curent = -1;
                    lastChar = to_ms_since_boot(get_absolute_time());

                }

                if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
                    print(" ");
                    if (USBMode[1]) {
                        sendKey(" ");
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += " ";
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    hasSpace = true;
                    if (recordMode) {
                        recordArr.pop_back();
                        recordArr.push_back(space);
                    }
                } else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
                    critical_section_enter_blocking(&elements_cs);

                    print("\n" + decodeChar(elements));
                    if (USBMode[1]) {
                        sendKey(decodeChar(elements));
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += decodeChar(elements);
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    elements.clear();
                    critical_section_exit(&elements_cs);

                    if (recordMode && recordArr.size() > 0) {
                        recordArr.push_back(gap);
                    }
                }

                break;
            case 4:
                if (curent == -1 && dit_state) {
                    doDit(bTime, bWeight);
                }
                if (dah_state && curent == -1) {
                    key(true);
                    if (curent != dah) {
                        straightChar = to_ms_since_boot(get_absolute_time());
                    }
                    curent = dah;

                    hasSpace = false;
                } else if (!dah_state && (curent == dah || curent == 3)) {
                    if (to_ms_since_boot(get_absolute_time()) - straightChar > 5) {
                        key(false);
                        critical_section_enter_blocking(&elements_cs);
                        if (to_ms_since_boot(get_absolute_time()) - straightChar > bTime * minDit && to_ms_since_boot(get_absolute_time()) - straightChar < bTime * ditDahThreshold) {
                            elements.push_back(dit);
                        } else if (to_ms_since_boot(get_absolute_time()) - straightChar > bTime * ditDahThreshold && to_ms_since_boot(get_absolute_time()) - straightChar < bTime * maxDah) {
                            elements.push_back(dah);
                        }
                        critical_section_exit(&elements_cs);

                        curent = -1;
                        lastChar = to_ms_since_boot(get_absolute_time());
                    }
                }

                if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
                    print(" ");
                    if (USBMode[1]) {
                        sendKey(" ");
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += " ";
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    hasSpace = true;
                    if (recordMode) {
                        recordArr.pop_back();
                        recordArr.push_back(space);
                    }
                } else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
                    critical_section_enter_blocking(&elements_cs);
                    print("\n" + decodeChar(elements));
                    if (USBMode[1]) {
                        sendKey(decodeChar(elements));
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += decodeChar(elements);
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    elements.clear();
                    critical_section_exit(&elements_cs);
                    if (recordMode && recordArr.size() > 0) {
                        recordArr.push_back(gap);
                    }
                }
                break;
            case 1:
                if (dah_state && dit_state) {
                    next = 3;
                } else if (dit_state && !dah_state && next != 3) {
                    if (curent == dah || curent == -1) {
                        next = dit;
                    }
                } else if (dah_state && !dit_state && next != 3) {
                    if (curent == dit || curent == -1) {
                        next = dah;
                    }
                }

                if (curent == -1) {
                    if (next == dit) {
                        doDit(bTime, bWeight);
                        next = -1;
                    } else if (next == dah) {
                        doDah(bTime, bWeight);
                        next = -1;
                    } else if (next == 3) {
                        if (last == dit) {
                            doDah(bTime, bWeight);
                        } else if (last == dah) {
                            doDit(bTime, bWeight);
                        }
                        next = -1;
                    }
                }

                if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
                    print(" ");
                    if (USBMode[1]) {
                        sendKey(" ");
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += " ";
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    hasSpace = true;
                    if (recordMode) {
                        recordArr.pop_back();
                        recordArr.push_back(space);
                    }
                } else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
                    critical_section_enter_blocking(&elements_cs);
                    print(decodeChar(elements));
                    if (USBMode[1]) {
                        sendKey(decodeChar(elements));
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += decodeChar(elements);
                    critical_section_exit(&decode_cs);

                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    elements.clear();
                    critical_section_exit(&elements_cs);
                    if (recordMode && recordArr.size() > 0) {
                        recordArr.push_back(gap);
                    }
                }

                break;
            case 0:
                if (curent == -1) {
                    if (last == dit && dit_state && dah_state) {
                        doDit(bTime, bWeight);
                    } else if (last == dah && dit_state && dah_state) {
                        doDah(bTime, bWeight);
                    } else if (dit_state) {
                        doDit(bTime, bWeight);
                    } else if (dah_state) {
                        doDah(bTime, bWeight);
                    }
                }
                if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
                    print(" ");
                    if (USBMode[1]) {
                        sendKey(" ");
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += " ";
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    hasSpace = true;
                    if (recordMode) {
                        recordArr.pop_back();
                        recordArr.push_back(space);
                    }
                } else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
                    critical_section_enter_blocking(&elements_cs);
                    print(decodeChar(elements));
                    if (USBMode[1]) {
                        sendKey(decodeChar(elements));
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += decodeChar(elements);
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }

                    elements.clear();
                    critical_section_exit(&elements_cs);
                    if (recordMode && recordArr.size() > 0) {
                        recordArr.push_back(gap);
                    }
                }

                break;
            case 2:
                if (!lastDit && dit_state) {
                    lastPressed = dit;
                }
                if (!lastDah && dah_state) {
                    lastPressed = dah;
                }
                if (curent == -1) {
                    if (lastPressed == dit && dit_state && dah_state) {
                        doDit(bTime, bWeight);
                    } else if (lastPressed == dah && dit_state && dah_state) {
                        doDah(bTime, bWeight);
                    } else if (dit_state) {
                        doDit(bTime, bWeight);
                    } else if (dah_state) {
                        doDah(bTime, bWeight);
                    }
                }
                if (to_ms_since_boot(get_absolute_time()) - lastChar > bTime * 7 && !hasSpace && curent == -1) {
                    print(" ");
                    if (USBMode[1]) {
                        sendKey(" ");
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += " ";
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    hasSpace = true;
                    if (recordMode) {
                        recordArr.pop_back();
                        recordArr.push_back(space);
                    }
                } else if (getElementSize() > 0 && to_ms_since_boot(get_absolute_time()) - lastChar > bTime * ditDahThreshold && curent == -1) {
                    critical_section_enter_blocking(&elements_cs);
                    print(decodeChar(elements));
                    if (USBMode[1]) {
                        sendKey(decodeChar(elements));
                    }
                    critical_section_enter_blocking(&decode_cs);
                    decode += decodeChar(elements);
                    critical_section_exit(&decode_cs);
                    if (selected_item == -1) {
                        nextdraw = 1;
                    }
                    elements.clear();
                    critical_section_exit(&elements_cs);
                    if (recordMode && recordArr.size() > 0) {
                        recordArr.push_back(gap);
                    }
                }

                break;

            default:
                break;
            }
        }
        lastDit = dit_state;
        lastDah = dah_state;
    }
}

void gpio_callback(uint gpio, uint32_t events) {
    if (rot) {
        rot->check(gpio, events);
    }
}


void setSpeed(int x) {
    if (x > 0) {
        speed = x;
        if (speed < speedMin) {
            speed = speedMin;
        } else if (speed > speedMax) {
            speed = speedMax;
        }
        basetime = 1200 / speed;
        print(std::format("change speed {}\n", speed));
        needSave = true;
    }

}

void setTone(int x) {
    if (x > 0) {
        critical_section_enter_blocking(&hw_cs);

        tone = x;
        level = ((125000000 / 125) / (tone)) / 2;
        pwm_set_wrap(pwm_gpio_to_slice_num(pwm_pin), (125000000 / 125) / (tone));
        if (currentLevel != 0) {
            pwm_set_gpio_level(pwm_pin, level);

        } else {
            pwm_set_gpio_level(pwm_pin, 0);
        }

        critical_section_exit(&hw_cs);
        needSave = true;
    }

}

void setWeight(int x) {
    if (x > 0) {
        weight = x;

    }
}

void setKeyerMode(int x) {
    if (x > -1) {
        keyerMode = x;
        needSave = true;
    }
}

void reset(bool screen) {
    for (int i = 0; i < optionList.size(); i++) {
        if (optionList.at(i).name == "Tone") {
            critical_section_enter_blocking(&hw_cs);
        }
        optionList.at(i).reset();
        if (optionList.at(i).name == "Tone") {
            critical_section_exit(&hw_cs);
        }
    }
    highScore = 0;
    ssd1306_clear(&disp);
    ssd1306_draw_string_with_font(&disp, 8 + (128 / 2) - ((13 * 7) / 2), 32 - (8 / 2), 1, font_8x5, "Settings Reset");
    ssd1306_show(&disp);
    sleep_ms(2000);
    needSave = true;
    critical_section_enter_blocking(&decode_cs);
    decode = "";
    critical_section_exit(&decode_cs);
}
void loadSettings() {
    const settings* opts = (const settings*)(XIP_BASE + FLASH_TARGET_OFFSET);

    if (opts->speed == -1 || opts->tone == -1 || opts->mute == -1 || opts->keyerMode == -1) {
        speed = defSpeed;
        tone = defTone;
        mute = defMute;
        keyerMode = defKeyerMode;
        USBMode[0] = defUSBMode0;
        USBMode[1] = defUSBMode1;
        USBMode[2] = defUSBMode2;
        dumbMIDI = defDumbMIDI;
        reverse = defReverse;
        highScore = 0;
        weight = defWeight;
        radio = defRadio;
        speedMin = defSpeedMin;
        speedMax = defSpeedMax;
    } else {
        speed = opts->speed;
        tone = opts->tone;
        mute = opts->mute;
        keyerMode = opts->keyerMode;
        USBMode[0] = opts->USBMode[0];
        USBMode[1] = opts->USBMode[1];
        USBMode[2] = opts->USBMode[2];
        dumbMIDI = opts->dumbMIDI;
        reverse = opts->reverse;
        highScore = opts->highScore;
        weight = opts->weight;
        radio = opts->radio;
        // speedMin = opts->speedMin;
        // speedMax = opts->speedMax;
        speedMin = defSpeedMin;
        speedMax = defSpeedMax;
    }
    setTone(tone);
    setSpeed(speed);
}

static void safeSave(void* param) {
    const settings* opts_ptr = (const settings*)param;
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(FLASH_TARGET_OFFSET, (const uint8_t*)opts_ptr, FLASH_PAGE_SIZE);
}


void saveSettings() {
    options = { speed, tone, mute, keyerMode,{ USBMode[0],USBMode[1],USBMode[2] },dumbMIDI,reverse, highScore, weight,radio,speedMin, speedMax };
    int rc = flash_safe_execute(safeSave, &options, UINT32_MAX);
    hard_assert(rc == PICO_OK);
}

void print(std::string str) {
    //uart_puts(uart0, str.c_str());
    //tud_cdc_n_write(0, (uint8_t const*)str.c_str(), str.length());
    //tud_cdc_n_write_flush(0);
}

void playStr() {
    std::vector<int> el;
    uint32_t timer = to_ms_since_boot(get_absolute_time());
    while (true) {
        el.clear();
        for (int x = 0; x < strs.size(); x++) {
            if (strs[x] == playbackStr.substr(0, 1)) {
                el = chars[x];
            }
        }
        if (el.empty()) {
            critical_section_enter_blocking(&decode_cs);
            decode += playbackStr.substr(0, 1);
            critical_section_exit(&decode_cs);
            print(playbackStr.substr(0, 1));
            while (to_ms_since_boot(get_absolute_time()) - timer < basetime * 7)
            {
                continue;
            }

        } else {
            for (int x = 0; x < el.size(); x++) {
                key(true);
                if (el[x] == dit) {
                    timer = to_ms_since_boot(get_absolute_time());
                    while (to_ms_since_boot(get_absolute_time()) - timer < basetime)
                    {
                        continue;
                    }

                } else if (el[x] == dah) {

                    timer = to_ms_since_boot(get_absolute_time());
                    while (to_ms_since_boot(get_absolute_time()) - timer < basetime * 3)
                    {
                        continue;
                    }
                }
                key(false);
                timer = to_ms_since_boot(get_absolute_time());
                while (to_ms_since_boot(get_absolute_time()) - timer < basetime)
                {
                    continue;
                }
            }

            while (to_ms_since_boot(get_absolute_time()) - timer < basetime * 3)
            {
                continue;
            }

            print(playbackStr.substr(0, 1));
            critical_section_enter_blocking(&decode_cs);
            decode += playbackStr.substr(0, 1);
            critical_section_exit(&decode_cs);

        }
        drawMain();

        playbackStr.erase(0, 1);
        if (playbackStr.length() == 0) {
            break;
        }
    }

    critical_section_enter_blocking(&decode_cs);
    decode += " ";
    critical_section_exit(&decode_cs);
    print(" ");
    sleep_ms(basetime * 7);
}

void serialD(std::string str) {
    if (serialDebug) {
        uart_puts(uart0, str.c_str());
    }
}

void tud_cdc_rx_cb(uint8_t itf) {
    char buf[CFG_TUD_CDC_RX_BUFSIZE] = { 0 };
    uint32_t count = tud_cdc_n_read(itf, buf, sizeof(buf));

    if (serialDebug) {
        for (int i = 0; i < 50;i++) {
            serialD(std::format("{:#x} ", (uint8_t)buf[i]));
        }
    }
    serialD("\n\n");
    char buff[256] = { 0 };
    uint8_t knobthing;
    switch (buf[0]) {
    case 0:
        switch (buf[1]) {
        case 1:
            watchdog_reboot(0, 0, 0);
            break;
        case 2:
            buff[0] = { 0x1F };
            tud_cdc_n_write(0, (void*)buff, 1);
            tud_cdc_n_write_flush(0);
            serialD(std::format("\n{:#x}\n", buff[0]));
            break;
        case 4:
            buff[0] = { buf[2] };
            tud_cdc_n_write(0, (void*)buff, 1);
            tud_cdc_n_write_flush(0);
            serialD(std::format("\n{:#x}\n", buff[0]));
            break;
        case 9:
            buff[0] = { 0x1F };
            tud_cdc_n_write(0, (void*)buff, 1);
            tud_cdc_n_write_flush(0);
            serialD(std::format("\n{:#x}\n", buff[0]));
            break;
        case 16:
            drawFlashMode();
            reset_usb_boot(0, 0);
            break;
        default:
            buff[0] = { 0x0 };
            tud_cdc_n_write(0, (void*)buff, 1);
            tud_cdc_n_write_flush(0);
            serialD(std::format("\n{:#x}\n", buff[0]));
            break;
        }
        break;
    case 1:
        if (wk3mode) {
            setTone(buf[1]);
        } else {
            if (buf[1] <= 10) setTone(tones[buf[1]]);
        }
        break;
    case 2:
        setSpeed(buf[1]);
        break;
    case 3:
        setWeight(buf[1]);
        break;
    case 5:
        speedMin = buf[1];
        speedMax = speedMin + buf[2];
        setSpeed(speed);
        break;
    case 6:
        pause = buf[1];
        setSpeed(speed);
        key(false);
        break;
    case 7:
        knobthing = ((speed - speedMin) / speedMax) * 31;
        knobthing = ((knobthing << 2) >> 2) + 128;
        buff[0] = { knobthing };
        tud_cdc_n_write(0, (void*)buff, 1);
        tud_cdc_n_write_flush(0);
        serialD(std::format("\n{:#x}\n", buff[0]));
        break;
    case 8:
        if (playbackStr.size() > 0) {
            playbackStr.substr(0, playbackStr.size() - 1);
        }
        break;
    case 10:
        break;
    default:
        for (int i = 0; i < CFG_TUD_CDC_RX_BUFSIZE;i++) {
            buf[i] = std::toupper(buf[i]);
            if (buf[i] == 0x00) {
                break;
            }
        }
        playbackStr += std::string(buf);
        break;
    }

    //     char buff[1] = { 0x8C };
    //     tud_cdc_n_write(0, (void*)buff, 1);
    //     tud_cdc_n_write_flush(0);
    //     uart_puts(uart0, "\n0x8C\n");
    // }
    // } else if (buf[0] == 0x00 && buf[1] == 0x17 || buf[1] == 0x18) {
    //     char buff[1] = { 0xC0 };
    //     tud_cdc_n_write(0, (void*)buff, 1);
    //     tud_cdc_n_write_flush(0);
    //     uart_puts(uart0, "\n0xC0\n");
    // } else if (buf[0] == 0x0F && buf[17] != 0x00) {
    //         char buff[1] = { 0x8C };
    //         tud_cdc_n_write(0, (void*)buff, 1);
    //         tud_cdc_n_write_flush(0);
    //         uart_puts(uart0, "\n0x8C\n");
    //     } else if (buf[0] == 0x02) {
    //         setSpeed(buf[1]);
    //         if (selected_item == -1) {
    //             drawMain();
    //         } else {
    //             for (int i = 0; i < optionList.size(); i++) {
    //                 optionList.at(i).load();
    //                 drawMenu();
    //             }
    //         }
    //     }


// tud_cdc_n_write(0, buf, CFG_TUD_CDC_RX_BUFSIZE);
// tud_cdc_n_write_flush(0);
// tud_cdc_n_write(0, (void*)asciichar, 1);
// asciichar += 1;
// tud_cdc_n_write_flush(0);

}