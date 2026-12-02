// RP2040 上的 XInput 设备兼容层（接口模仿 ArduinoXInput，供 RhythKeyPro 固件使用）
// 依赖：arduino-pico 核心 + "Adafruit TinyUSB" USB 栈。
// 设备描述符参照 Xbox 360 手柄（VID 045E / PID 028E，接口 class FF / subclass 5D / protocol 01）。
// 实现思路参照 GP2040-CE 的 XInputDriver（MIT）。
#ifndef XINPUT_RP2040_H
#define XINPUT_RP2040_H

#include <Arduino.h>

#ifndef USE_TINYUSB
#error "请在 Arduino IDE 的 工具 -> USB Stack 中选择 Adafruit TinyUSB（arduino-cli 用 --board-options usbstack=tinyusb）"
#endif

// 编号与 ArduinoXInput 保持一致。0（BUTTON_LOGO）在固件里用作"未映射"，不会被发送。
enum XInputControl : uint8_t {
    BUTTON_LOGO = 0,
    BUTTON_A, BUTTON_B, BUTTON_X, BUTTON_Y,
    BUTTON_LB, BUTTON_RB,
    BUTTON_BACK, BUTTON_START,
    BUTTON_L3, BUTTON_R3,
    DPAD_UP, DPAD_DOWN, DPAD_LEFT, DPAD_RIGHT,
    TRIGGER_LEFT, TRIGGER_RIGHT,
    JOY_LEFT, JOY_RIGHT,
};

enum class XInputReceiveType : uint8_t { Rumble = 0, LEDs = 1 };

class XInputController {
public:
    void begin();                       // 兼容旧接口；USB 在启动时已初始化
    void setAutoSend(bool autoSend) { _autoSend = autoSend; }

    void press(uint8_t button);
    void release(uint8_t button);
    void setJoystickX(uint8_t joy, int16_t x);
    void setJoystickY(uint8_t joy, int16_t y);
    void setTrigger(uint8_t trigger, uint8_t value);

    bool send();                        // 手动发送一次当前状态
    bool connected() const;

    void setReceiveCallback(void (*cb)(uint8_t packetType)) { _recvCb = cb; }
    uint8_t getRumbleLeft() const { return _rumbleL; }
    uint8_t getRumbleRight() const { return _rumbleR; }
    uint8_t getPlayer() const { return _ledPattern; }   // 灯模式码，未使用

    // 内部：由 USB 回调调用
    void _onOutReport(const uint8_t* data, uint16_t len);
    void _reportSent();

private:
    void changed();
    uint8_t _report[20] = {0x00, 0x14};
    volatile bool _dirty = false;
    bool _autoSend = true;
    void (*_recvCb)(uint8_t) = nullptr;
    volatile uint8_t _rumbleL = 0, _rumbleR = 0, _ledPattern = 0;
};

extern XInputController XInput;

#endif
