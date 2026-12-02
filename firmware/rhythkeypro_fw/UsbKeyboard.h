#ifndef USB_KEYBOARD_H
#define USB_KEYBOARD_H

#include <Arduino.h>

// HID 键盘用法码（USB HID Usage Tables, Keyboard/Keypad 页）
#define HIDKEY_F1  0x3A
#define HIDKEY_F2  0x3B
#define HIDKEY_F3  0x3C
#define HIDKEY_F4  0x3D
#define HIDKEY_F5  0x3E
#define HIDKEY_F6  0x3F
#define HIDKEY_F7  0x40
#define HIDKEY_F8  0x41
#define HIDKEY_F9  0x42
#define HIDKEY_F10 0x43
#define HIDKEY_F11 0x44
#define HIDKEY_F12 0x45

// NKRO 键盘（位图报告）：1 字节修饰键 + 14 字节位图（用法码 0x04~0x73，共 112 键），共 15 字节。
// 键盘作为 XInput 之外的第二个 USB 接口（复合设备）。
class UsbKeyboard {
public:
    void press(uint8_t usage);      // 用法码 0x04~0x73，或修饰键 0xE0~0xE7
    void release(uint8_t usage);
    void releaseAll();
    void update();                  // 每圈主循环调用：报告有变化且接口空闲时发送
private:
    uint8_t _report[15] = {0};
    bool _dirty = false;
    bool set(uint8_t usage, bool down);
};

extern UsbKeyboard usbKeyboard;

// 在 USB 栈初始化之前注册键盘接口（由 XInput.cpp 的 TinyUSB_Device_Init 调用）
void usbKeyboardRegister();

#endif
