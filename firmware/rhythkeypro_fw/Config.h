#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include "XInput.h"
#include <FastLED.h>
#include "UsbKeyboard.h"

// USB 身份。设备是复合设备（XInput + HID 键盘）
#define RK_USB_VID 0xCAFE
#define RK_USB_PID 0xA115
#define RK_USB_MANUFACTURER "pStrikeZ"
#define RK_USB_PRODUCT "RhythKey Pro"   // 最多 32 个字符

// WS2812 数据引脚（FastLED 需要编译期常量）
#define LED_DATA_PIN 1

// RP2040-Zero 板载 WS2812（GP16），常亮的状态灯，颜色 #00FFFF
#define STATUS_LED_PIN 16
#define STATUS_LED_COLOR 0x00FFFF
#define STATUS_LED_BRIGHTNESS 10   // 固定亮度（10/255），不随亮度键变化

// 按键矩阵尺寸：4 行 × 5 列，共 20 个输入（12 个键 + SW1~SW6 + 2 个编码器按下）
#define MATRIX_ROWS 4
#define MATRIX_COLS 5

// 硬件配置结构体
struct HardwareConfig {
    // 引脚定义
    struct Pins {
        // RP2040-Zero：数字为 GPIO 编号（对应 PCB 网络 ROW0~3 / KI1~5 / ECR* / LEDDATA00 / POT1）
        uint8_t row[MATRIX_ROWS] = {9, 10, 11, 3}; // ROW0, ROW1, ROW2, ROW3
        uint8_t col[MATRIX_COLS] = {8, 6, 5, 7, 4};// KI1 ~ KI5
        uint8_t encoder[4] = {12, 13, 14, 15};     // ENC1_A, ENC1_B, ENC2_A, ENC2_B
        uint8_t led = LED_DATA_PIN;                // LEDDATA00
        uint8_t potentiometer = 26;                // POT1（GP26 / ADC0）
    } pins;

    // LED配置
    struct LED {
        uint8_t count = 12;
        uint8_t brightness = 80;
        EOrder colorOrder = GRB;
    } led;

    // 电位器配置
    struct Potentiometer {
        int deadzone = 3;
        int centerValue = 512;
        int maxValue = 1023;
    } pot;

    // 编码器配置
    struct Encoder {
        int16_t joystickMax = 32767;
        int16_t joystickMin = -32768;
        int16_t joystickResetHigh = -32768;
        int16_t joystickResetLow = 32767;
        int16_t step = 2048;
    } encoder;
};

// 游戏配置结构体
struct GameConfig {
    // 矩阵位置 (行, 列) 与实物的对应（行 = ROW0~3，列 = KI1~5）：
    //        列0(KI1)  列1(KI2)  列2(KI3)  列3(KI4)  列4(KI5)
    // 行0    右菜单    SW6模式   SW4       SW5       右绿
    // 行1    编码器2键 右侧键    右下      右蓝      右红
    // 行2    左侧键    左绿      左下      左蓝      左红
    // 行3    左菜单    SW2亮度+  SW3       编码器1键 SW1亮度-
    // 按钮映射 (行, 列) -> XInput按钮
    uint16_t buttonMap[MATRIX_ROWS][MATRIX_COLS] = {
        {BUTTON_START, 0,          0, 0, BUTTON_Y},
        {BUTTON_R3,    BUTTON_RB,  BUTTON_A, BUTTON_B, BUTTON_X},
        {BUTTON_LB,    DPAD_UP,    DPAD_DOWN, DPAD_RIGHT, DPAD_LEFT},
        {BUTTON_BACK,  0,          0, BUTTON_L3, 0}
    };

    // 键盘映射 (行, 列) -> HID 键盘用法码，0 = 不映射。该位置只发键盘，不发 XInput（XInput 映射见上面 buttonMap）。
    uint8_t keyboardMap[MATRIX_ROWS][MATRIX_COLS] = {
        {0, 0, HIDKEY_F2, HIDKEY_F3, 0},   // SW4 -> F2, SW5 -> F3
        {0, 0, 0, 0, 0},
        {0, 0, 0, 0, 0},
        {0, 0, HIDKEY_F1, 0, 0}            // SW3 -> F1
    };

    // LED主题色彩
    struct LEDTheme {
        CRGB ongeki[12] = {
            CRGB(128,0,128),    // 1 紫色，左侧键
            CRGB::Red,          // 2 红色，左菜单键
            CRGB::Red,          // 3 红色，左红
            CRGB::Green,        // 4 绿色，左绿
            CRGB::Blue,         // 5 蓝色，左蓝
            CRGB::White,        // 6 白色，左下
            CRGB::White,        // 7 白色，右下
            CRGB::Red,          // 8 红色，右红
            CRGB::Green,        // 9 绿色，右绿
            CRGB::Blue,         // 10 蓝色，右蓝
            CRGB::Yellow,       // 11 黄色，右菜单键
            CRGB(128,0,128)     // 12 紫色，右侧键
        };

        CRGB various[12] = {
            CRGB::Black,        // 1 熄灭，左侧键
            CRGB::Black,        // 2 熄灭，左菜单键
            CRGB::White,        // 3 白色，左红
            CRGB::White,        // 4 白色，左绿
            CRGB::White,        // 5 白色，左蓝
            CRGB(0,128,128),    // 6 青色，左下
            CRGB(0,128,128),    // 7 青色，右下
            CRGB::White,        // 8 白色，右红
            CRGB::White,        // 9 白色，右绿
            CRGB::White,        // 10 白色，右蓝
            CRGB::Black,        // 11 熄灭，右菜单键
            CRGB::Black         // 12 熄灭，右侧键
        };
    } ledTheme;

    // 侧键屏蔽按键列表
    struct SideKeyMask {
        struct MaskButton {
            uint8_t row;
            uint8_t col;
        };

        MaskButton buttons[4] = {
            {2, 0}, // 左侧键
            {3, 0}, // 左菜单键
            {0, 0}, // 右菜单键
            {1, 1}  // 右侧键
        };

        uint8_t count = 4;
    } sideKeyMask;

    // 长按触发配置（仅在 ONGEKI 模式下生效）
    struct LongPressConfig {
        struct LongPressButton {
            uint8_t row;
            uint8_t col;
        };

        LongPressButton buttons[2] = {
            {3, 0}, // 左菜单键
            {0, 0}  // 右菜单键
        };

        uint8_t count = 2;
        unsigned long holdDuration = 3000; // 毫秒
    } longPress;

    // 模式切换键（SW6），松手时触发
    struct ToggleKey {
        uint8_t row = 0;
        uint8_t col = 1;
    } toggleKey;

    // 长按进入 BOOTSEL（刷固件模式）的按键：SW6（同时也是模式切换键），按住 3 秒
    // （模式切换在松手时才触发，所以按住 3 秒进入 BOOTSEL 时不会切换模式）
    struct BootselKey {
        uint8_t row = 0;
        uint8_t col = 1;
        unsigned long holdDuration = 3000; // 毫秒
    } bootselKey;

    // 亮度调节键配置（矩阵坐标）
    struct BrightnessKeys {
        uint8_t decreaseRow = 3;  uint8_t decreaseCol = 4;  // (3,4) = SW1 → 亮度降低
        uint8_t increaseRow = 3;  uint8_t increaseCol = 1;  // (3,1) = SW2 → 亮度增加
    } brightnessKeys;
};

// 枚举定义
enum ControllerMode {
    MODE_ONGEKI = 0,
    MODE_VARIOUS,
    MODE_COUNT  // 哨兵值，必须始终在最后
};

enum ButtonIndex {
    BTN_LEFT = 0,
    BTN_LEFT_MENU,
    BTN_LEFT_RED,
    BTN_LEFT_GREEN,
    BTN_LEFT_BLUE,
    BTN_LEFT_BOTTOM,
    BTN_RIGHT_BOTTOM,
    BTN_RIGHT_RED,
    BTN_RIGHT_GREEN,
    BTN_RIGHT_BLUE,
    BTN_RIGHT_MENU,
    BTN_RIGHT
};

enum EncoderDirection {
    DIR_NONE = 0,
    DIR_CLOCKWISE = 1,
    DIR_COUNTER_CLOCKWISE = -1
};

// Rumble LED 协议常量
// 颜色查找表：熄灭(0), 红(1), 绿(2), 蓝(3), 黄(4)
const CRGB RUMBLE_COLOR_TABLE[5] = {
    CRGB::Black,
    CRGB::Red,
    CRGB::Green,
    CRGB::Blue,
    CRGB(255, 255, 0)
};

// 被 rumble 动态控制的 LED 物理索引（左红/左绿/左蓝/右红/右绿/右蓝）
const uint8_t DYNAMIC_LED_INDICES[6] = {
    BTN_LEFT_RED,    // 2
    BTN_LEFT_GREEN,  // 3
    BTN_LEFT_BLUE,   // 4
    BTN_RIGHT_RED,   // 7
    BTN_RIGHT_GREEN, // 8
    BTN_RIGHT_BLUE   // 9
};

const uint8_t DYNAMIC_LED_COUNT = 6;

// 全局配置实例
extern HardwareConfig hardwareConfig;
extern GameConfig gameConfig;

#endif // CONFIG_H