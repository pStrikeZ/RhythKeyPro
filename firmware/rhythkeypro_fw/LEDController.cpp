#include "LEDController.h"
#include <string.h>  // memcmp, memcpy

// 板载状态灯（1 颗）
static CRGB statusLed[1];

void LEDController::showAll() {
    FastLED[0].showLeds(FastLED.getBrightness());          // 灯带：全局亮度
    FastLED[1].showLeds(STATUS_LED_BRIGHTNESS);            // 板载灯：固定亮度
}

LEDController::LEDController() : leds(nullptr), prevLeds(nullptr), initialized(false) {
}

LEDController::~LEDController() {
    if (leds) {
        delete[] leds;
    }
    if (prevLeds) {
        delete[] prevLeds;
    }
}

void LEDController::begin() {
    if (initialized) return;

    leds = new CRGB[hardwareConfig.led.count];
    prevLeds = new CRGB[hardwareConfig.led.count];
    if (!leds || !prevLeds) return;

    // 初始化 prevLeds 为全黑之外的值，确保首次 show 一定触发
    memset((void*)prevLeds, 0xFF, sizeof(CRGB) * hardwareConfig.led.count);

    FastLED.addLeds<WS2812, LED_DATA_PIN, GRB>(leds, hardwareConfig.led.count)
        .setCorrection(TypicalLEDStrip);
    // 板载 WS2812：常亮 #00FFFF，固定 10% 亮度（见 showAll），不加色彩校正以保证颜色准确
    FastLED.addLeds<WS2812, STATUS_LED_PIN, GRB>(statusLed, 1);
    statusLed[0] = CRGB(STATUS_LED_COLOR);

    FastLED.setBrightness(hardwareConfig.led.brightness);

    initialized = true;
}

void LEDController::update(const CRGB* theme) {
    if (!initialized || !leds) return;

    applyTheme(theme);
    showIfDirty();
}

void LEDController::updateWithOverlay(const CRGB* theme, const volatile uint8_t (*overlay)[3],
                                       const uint8_t* indices, uint8_t count) {
    if (!initialized || !leds) return;

    // 先铺底主题色
    applyTheme(theme);

    // 覆盖动态位置（volatile CRGB 不能直接赋值，需逐字段拷贝）
    for (uint8_t i = 0; i < count; i++) {
        uint8_t idx = indices[i];
        if (idx < hardwareConfig.led.count) {
            leds[idx].r = overlay[i][0];
            leds[idx].g = overlay[i][1];
            leds[idx].b = overlay[i][2];
        }
    }

    showIfDirty();
}

void LEDController::setBrightness(uint8_t brightness) {
    if (!initialized) return;

    hardwareConfig.led.brightness = brightness;
    FastLED.setBrightness(brightness);
    // 亮度变化不体现在 leds 数组中，需要强制刷新
    showAll();
    if (prevLeds) {
        memcpy(prevLeds, leds, sizeof(CRGB) * hardwareConfig.led.count);
    }
}

void LEDController::applyTheme(const CRGB* theme) {
    if (!leds || !theme) return;

    for (uint8_t i = 0; i < hardwareConfig.led.count; i++) {
        leds[i] = theme[i];
    }
}

void LEDController::showIfDirty() {
    if (!initialized || !prevLeds) return;

    // 比较当前 leds 和上次快照，相同则跳过
    if (memcmp(leds, prevLeds, sizeof(CRGB) * hardwareConfig.led.count) == 0) {
        return;
    }

    showAll();
    memcpy(prevLeds, leds, sizeof(CRGB) * hardwareConfig.led.count);
}