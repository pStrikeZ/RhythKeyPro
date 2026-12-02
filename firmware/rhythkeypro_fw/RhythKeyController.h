#ifndef RHYTHKEY_CONTROLLER_H
#define RHYTHKEY_CONTROLLER_H

#include <Arduino.h>
#include "Config.h"
#include "LEDController.h"
#include "EncoderController.h"
#include "PotentiometerController.h"
#include "ButtonMatrix.h"
#include "ModeManager.h"
#include "RumbleLEDReceiver.h"
#include "BrightnessManager.h"

class RhythKeyController {
public:
    RhythKeyController() = default;
    ~RhythKeyController() = default;

    // 初始化控制器
    void begin();

    // 主循环更新
    void update();

    // 获取当前模式
    ControllerMode getMode() const { return modeManager.getMode(); }
    bool isOngekiMode() const { return modeManager.isOngekiMode(); }

private:
    void checkBootselHold();
    unsigned long bootselHoldStart = 0;

    LEDController ledController;
    EncoderController encoderController;
    PotentiometerController potController;
    ButtonMatrix buttonMatrix;
    ModeManager modeManager;
    BrightnessManager brightnessManager;
};

#endif // RHYTHKEY_CONTROLLER_H