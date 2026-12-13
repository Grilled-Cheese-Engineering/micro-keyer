#include "display.h"
#include <string>
#include <format>
#include <string_view>
#include <sstream>
#include "hardware/adc.h"

ssd1306_t disp;
int offset = 0;
int screen;
void drawMain() {
    screen = 1;
    offset = 0;
    ssd1306_clear(&disp);
    std::string status = std::format("{} WPM ", speed);

    gpio_pull_up(19);
    sleep_ms(2);

    uint32_t x = 0;
    for (int i = 0; i < 50; i++) {
        x += adc_read();
    }
    gpio_pull_down(19);

    float avg = x / 50.0f;

    float v = (avg / 595.24375f);
    std::string voltage = std::format(" {:.2f}% ", std::clamp(((v - 3.3f) / (4.1f - 3.3f)) * 100.0f, 0.0f, 100.0f));

    ssd1306_draw_string_with_font(&disp, 128 - ((voltage.length() * 5) + (voltage.length() - 1)) - ((status.length() * 5) + (status.length() - 1)) - 8, 2, 1, font_8x5, voltage.c_str());

    ssd1306_draw_string_with_font(&disp, 128 - ((status.length() * 5) + (status.length() - 1)), 2, 1, font_8x5, status.c_str());

    ssd1306_draw_string_with_font(&disp, 0, 2, 1, font_8x5, std::format(" V{}", PICO_PROGRAM_VERSION_STRING).c_str());
    ssd1306_draw_inverted_square(&disp, 0, 0, 129, 10);

    std::string arr[] = { "", "", "", "", "" };
    //uart_puts(uart0, std::format("{} {}\n", decode.length(), decode.length() / 22).c_str());
    critical_section_enter_blocking(&decode_cs);

    if (decode.length() > 105) {
        decode = decode.substr(decode.length() - 85, 85);

    }

    if (decode.length() <= 21) {
        arr[0] = decode;
    } else if (decode.length() <= 42) {
        arr[0] = decode.substr(0, 21);
        arr[1] = decode.substr(21, 21);
    } else if (decode.length() <= 63) {
        arr[0] = decode.substr(0, 21);
        arr[1] = decode.substr(21, 21);
        arr[2] = decode.substr(42, 21);
    } else if (decode.length() <= 84) {
        arr[0] = decode.substr(0, 21);
        arr[1] = decode.substr(21, 21);
        arr[2] = decode.substr(42, 21);
        arr[3] = decode.substr(63, 21);
    } else if (decode.length() <= 105) {
        arr[0] = decode.substr(0, 21);
        arr[1] = decode.substr(21, 21);
        arr[2] = decode.substr(42, 21);
        arr[3] = decode.substr(63, 21);
        arr[4] = decode.substr(84, 21);
    }
    critical_section_exit(&decode_cs);


    ssd1306_draw_string_with_font(&disp, 0, 2 + (10 * 1), 1, font_8x5, arr[0].c_str());
    ssd1306_draw_string_with_font(&disp, 0, 2 + (10 * 2), 1, font_8x5, arr[1].c_str());
    ssd1306_draw_string_with_font(&disp, 0, 2 + (10 * 3), 1, font_8x5, arr[2].c_str());
    ssd1306_draw_string_with_font(&disp, 0, 2 + (10 * 4), 1, font_8x5, arr[3].c_str());
    ssd1306_draw_string_with_font(&disp, 0, 2 + (10 * 5), 1, font_8x5, arr[4].c_str());

    ssd1306_show(&disp);
    // print("\n\n");
    // for (int y = 0; y < 64; y++) {
    //     for (int x = 0; x < 128; x++) {
    //         if (dispbuf[x][y]) {
    //             print("#");
    //             ssd1306_draw_pixel(&disp, x, y);
    //         } else {
    //             print(" ");
    //         }
    //     }
    //     print("\n");
    // }
}

void drawMenu() {
    for (int i = 0; i < optionList.size(); i++) {
        optionList.at(i).load();
    }
    screen = 2;
    std::stringstream str;
    ssd1306_clear(&disp);

    if (selected_item < offset) {
        offset = selected_item;
    }
    if (selected_item > offset + 3) {
        offset = selected_item - 3;
    }

    for (int i = 0; i + offset < optionList.size() && i < 5; i++) {

        ssd1306_draw_string_with_font(&disp, 4, 5 + (15 * i), 1, font_8x5, optionList.at(i + offset).name.c_str());
        if (optionList.at(i + offset).useValueIndex) {
            ssd1306_draw_string_with_font(&disp, 124 - ((optionList.at(i + offset).arr.at(optionList.at(i + offset).valueIndex).length() * 5) + (optionList.at(i + offset).arr.at(optionList.at(i + offset).valueIndex).length() - 1)), 5 + (15 * i), 1, font_8x5, optionList.at(i + offset).arr.at(optionList.at(i + offset).valueIndex).c_str());
        } else if (optionList.at(i + offset).useBool) {
            ssd1306_draw_empty_square(&disp, 115, 4 + (15 * i), 8, 8);

            if (optionList.at(i + offset).value) {
                ssd1306_draw_square(&disp, 117, 6 + (15 * i), 5, 5);
            }
        } else if (!optionList.at(i + offset).useAction) {

            str << std::vformat(optionList.at(i + offset).format, std::make_format_args(optionList.at(i + offset).value));
            ssd1306_draw_string_with_font(&disp, 124 - ((str.str().length() * 5) + (str.str().length() - 1)), 5 + (15 * i), 1, font_8x5, str.str().c_str());
        }
        str.str("");
        str.clear();


    }
    ssd1306_draw_empty_square(&disp, 0, 2 + (15 * (selected_item - offset)), 127, 12);
    if (clicked_item > 0 && !optionList.at(clicked_item).useBool) {
        ssd1306_draw_inverted_square(&disp, 1, 3 + (15 * (selected_item - offset)), 126, 11);
    }

    ssd1306_show(&disp);
    // for (int y = 0; y < 64; y++) {
    //     for (int x = 0; x < 128; x++) {
    //         if (dispbuf[x][y]) {
    //             print("#");
    //             ssd1306_draw_pixel(&disp, x, y);
    //         } else {
    //             print(" ");
    //         }
    //     }
    //     print("\n");
    // }
}

void drawFlashMode() {
    ssd1306_clear(&disp);
    ssd1306_draw_string_with_font(&disp, (128 - (13 * 5)) / 2, (64 - 8) / 2, 1, font_8x5, "Flashing Mode");
    ssd1306_show(&disp);
}

void drawInfo() {
    ssd1306_clear(&disp);
    ssd1306_draw_string_with_font(&disp, 0, 1, 1, font_8x5, std::format("Micro Keyer V{}", PICO_PROGRAM_VERSION_STRING).c_str());
    ssd1306_draw_string_with_font(&disp, 0, 1 + (2 * 11), 1, font_8x5, "Firmware by:");
    ssd1306_draw_string_with_font(&disp, 0, 1 + (3 * 11), 1, font_8x5, "Lucas Moidel KO6LBA");
    ssd1306_draw_string_with_font(&disp, 0, 1 + (5 * 11), 1, font_8x5, std::format("Git Hash: {}", kGitHash).c_str());
    ssd1306_show(&disp);
    bool clicked = false;
    while (true) {
        if (gpio_get(rot_sw) && clicked) {

            clicked_item = -1;
            selected_item = -1;
            nextdraw = 1;
            break;
        }
        if (!gpio_get(rot_sw) && !clicked) {
            clicked = true;
        }
    }
}