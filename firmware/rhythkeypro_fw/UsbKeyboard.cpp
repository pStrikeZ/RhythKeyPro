#include "UsbKeyboard.h"

#ifdef USE_TINYUSB
#include <Adafruit_TinyUSB.h>

UsbKeyboard usbKeyboard;

static const uint8_t kReportDesc[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,               // Generic Desktop / Keyboard / Application
    // 修饰键 8 位
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    // 普通键位图：用法 0x04..0x73 共 112 位
    0x05, 0x07, 0x19, 0x04, 0x29, 0x73,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x70, 0x81, 0x02,
    0xC0,
};

static Adafruit_USBD_HID usbHid;

void usbKeyboardRegister() {
    usbHid.setPollInterval(1);
    usbHid.setReportDescriptor(kReportDesc, sizeof(kReportDesc));
    usbHid.begin();
}

bool UsbKeyboard::set(uint8_t usage, bool down) {
    uint8_t* b;
    uint8_t mask;
    if (usage >= 0xE0 && usage <= 0xE7) {
        b = &_report[0];
        mask = 1 << (usage - 0xE0);
    } else if (usage >= 0x04 && usage <= 0x73) {
        uint8_t i = usage - 0x04;
        b = &_report[1 + i / 8];
        mask = 1 << (i % 8);
    } else {
        return false;
    }
    uint8_t old = *b;
    if (down) *b |= mask; else *b &= ~mask;
    if (*b != old) _dirty = true;
    return true;
}

void UsbKeyboard::press(uint8_t usage)   { if (set(usage, true))  update(); }
void UsbKeyboard::release(uint8_t usage) { if (set(usage, false)) update(); }

void UsbKeyboard::releaseAll() {
    for (uint8_t i = 0; i < sizeof(_report); i++) {
        if (_report[i]) { _report[i] = 0; _dirty = true; }
    }
    update();
}

void UsbKeyboard::update() {
    if (!_dirty) return;
    if (!usbHid.ready()) return;               // 上一包没发完或未连接：保持 dirty，下一圈再试
    if (usbHid.sendReport(0, _report, sizeof(_report))) _dirty = false;
}
#endif
