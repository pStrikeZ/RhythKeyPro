#include "XInput.h"
#include "Config.h"
#include "UsbKeyboard.h"

#ifdef USE_TINYUSB
#include <Adafruit_TinyUSB.h>
#include "device/usbd_pvt.h"

XInputController XInput;

// ---------------------------------------------------------------- USB 描述符
static const uint8_t EP_SIZE = 32;

class XInputInterface : public Adafruit_USBD_Interface {
public:
    uint8_t itf = 0, epIn = 0, epOut = 0;
    void alloc() {
        itf = TinyUSBDevice.allocInterface(1);
        epIn = TinyUSBDevice.allocEndpoint(true);
        epOut = TinyUSBDevice.allocEndpoint(false);
    }
    uint16_t getInterfaceDescriptor(uint8_t, uint8_t* buf, uint16_t bufsize) override {
        const uint8_t desc[] = {
            // 接口：Vendor, subclass 0x5D, protocol 0x01
            9, TUSB_DESC_INTERFACE, itf, 0, 2, 0xFF, 0x5D, 0x01, 0,
            // Xbox 360 厂商描述符 (type 0x21)
            17, 0x21, 0x00, 0x01, 0x01, 0x25, epIn, 0x14, 0, 0, 0, 0, 0x13, epOut, 0x08, 0, 0,
            // IN 端点
            7, TUSB_DESC_ENDPOINT, epIn, TUSB_XFER_INTERRUPT, EP_SIZE, 0, 1,
            // OUT 端点
            7, TUSB_DESC_ENDPOINT, epOut, TUSB_XFER_INTERRUPT, EP_SIZE, 0, 8,
        };
        if (buf) {
            if (bufsize < sizeof(desc)) return 0;
            memcpy(buf, desc, sizeof(desc));
        }
        return sizeof(desc);
    }
};
static XInputInterface xItf;

// ---------------------------------------------------------------- TinyUSB 自定义设备类
static uint8_t g_epIn = 0, g_epOut = 0;
static uint8_t g_outBuf[EP_SIZE] __attribute__((aligned(4)));
static uint8_t g_inBuf[20] __attribute__((aligned(4)));
static volatile bool g_inBusy = false;

static void xd_init(void) {}
static void xd_reset(uint8_t) { g_epIn = g_epOut = 0; g_inBusy = false; }

static uint16_t xd_open(uint8_t rhport, tusb_desc_interface_t const* itf, uint16_t max_len) {
    if (itf->bInterfaceClass != 0xFF || itf->bInterfaceSubClass != 0x5D || itf->bInterfaceProtocol != 0x01) return 0;
    const uint16_t len = sizeof(tusb_desc_interface_t) + 17 + 2 * sizeof(tusb_desc_endpoint_t);
    TU_VERIFY(max_len >= len, 0);
    uint8_t const* p = tu_desc_next(itf);              // 0x21 描述符
    TU_VERIFY(p[1] == 0x21, 0);
    p = tu_desc_next(p);                               // 端点描述符
    TU_ASSERT(usbd_open_edpt_pair(rhport, p, itf->bNumEndpoints, TUSB_XFER_INTERRUPT, &g_epOut, &g_epIn), 0);
    g_inBusy = false;
    usbd_edpt_xfer(rhport, g_epOut, g_outBuf, EP_SIZE, false);   // 开始接收震动/LED 包
    return len;
}

static bool xd_control(uint8_t, uint8_t, tusb_control_request_t const*) { return true; }

static bool xd_xfer(uint8_t rhport, uint8_t ep, xfer_result_t result, uint32_t n) {
    if (ep == g_epIn) {
        g_inBusy = false;
        XInput._reportSent();
    } else if (ep == g_epOut) {
        if (result == XFER_RESULT_SUCCESS) XInput._onOutReport(g_outBuf, n);
        usbd_edpt_xfer(rhport, g_epOut, g_outBuf, EP_SIZE, false);
    }
    return true;
}

static const usbd_class_driver_t xDriver = {
#if CFG_TUSB_DEBUG >= 2
    .name = "XINPUT",
#endif
    .init = xd_init, .reset = xd_reset, .open = xd_open,
    .control_xfer_cb = xd_control, .xfer_cb = xd_xfer, .sof = NULL,
};

extern "C" usbd_class_driver_t const* usbd_app_driver_get_cb(uint8_t* count) {
    *count = 1;
    return &xDriver;
}

// ---------------------------------------------------------------- MS OS 2.0 描述符
// 复合设备里 Windows 不会按设备级 ID 把 XUSB 驱动绑上来，要通过 MS OS 描述符告诉它：
// 接口 0 的兼容 ID 是 "XUSB10"。库里 0xEE 字符串回调不能覆盖（OS 1.0 走不通），所以用 OS 2.0（BOS）。
static const uint8_t MSOS_VENDOR_CODE = 0x20;
static const uint8_t msosDescSet[] = {
    10, 0, 0x00, 0x00, 0x00, 0x00, 0x03, 0x06, 46, 0,              // 描述符集头（Windows 8.1+），总长 46
    8, 0, 0x01, 0x00, 0, 0, 36, 0,                                  // 配置子集头（配置 0）
    8, 0, 0x02, 0x00, 0, 0, 28, 0,                                  // 功能子集头（首个接口 0）
    20, 0, 0x03, 0x00, 'X', 'U', 'S', 'B', '1', '0', 0, 0,          // 兼容 ID
    0, 0, 0, 0, 0, 0, 0, 0,                                         // 子兼容 ID
};
static const uint8_t bosDesc[] = {
    5, 0x0F, 33, 0, 1,                                              // BOS 头：总长 33，1 个能力描述符
    28, 0x10, 0x05, 0,                                              // 平台能力
    0xDF, 0x60, 0xDD, 0xD8, 0x89, 0x45, 0xC7, 0x4C, 0x9C, 0xD2, 0x65, 0x9D, 0x9E, 0x64, 0x8A, 0x9F, // MS OS 2.0 UUID
    0x00, 0x00, 0x03, 0x06,                                         // Windows 8.1
    sizeof(msosDescSet), 0,                                         // 描述符集长度
    MSOS_VENDOR_CODE, 0,                                            // 厂商请求码、alt enum
};

extern "C" uint8_t const* tud_descriptor_bos_cb(void) { return bosDesc; }

extern "C" bool tud_vendor_control_xfer_cb(uint8_t rhport, uint8_t stage, tusb_control_request_t const* req) {
    if (req->bmRequestType_bit.type == TUSB_REQ_TYPE_VENDOR && req->bRequest == MSOS_VENDOR_CODE && req->wIndex == 7) {
        if (stage == CONTROL_STAGE_SETUP) return tud_control_xfer(rhport, req, (void*)msosDescSet, sizeof(msosDescSet));
        return true;
    }
    return false;
}

// 覆盖库里的弱符号：不加 CDC 串口，设备类保持 0（按接口区分），暴露 XInput 接口 + HID 键盘接口。
void TinyUSB_Device_Init(uint8_t rhport) {
    TinyUSBDevice.clearConfiguration();
    TinyUSBDevice.setID(RK_USB_VID, RK_USB_PID);
    TinyUSBDevice.setVersion(0x0201);                  // 2.01：Windows 才会去读 BOS（MS OS 2.0）
    TinyUSBDevice.setDeviceVersion(0x0200);
    TinyUSBDevice.setManufacturerDescriptor(RK_USB_MANUFACTURER);
    TinyUSBDevice.setProductDescriptor(RK_USB_PRODUCT);
    TinyUSBDevice.setConfigurationMaxPower(500);
    xItf.alloc();
    TinyUSBDevice.addInterface(xItf);                  // 接口 0：XInput
    usbKeyboardRegister();                             // 接口 1：HID 键盘
    TinyUSB_Port_InitDevice(rhport);
}

// ---------------------------------------------------------------- 手柄状态
static const uint16_t BTN_MASK[] = {
    0x0400,                 // LOGO (guide)
    0x1000, 0x2000, 0x4000, 0x8000,   // A B X Y
    0x0100, 0x0200,         // LB RB
    0x0020, 0x0010,         // BACK START
    0x0040, 0x0080,         // L3 R3
    0x0001, 0x0002, 0x0004, 0x0008,   // UP DOWN LEFT RIGHT
};

void XInputController::begin() {}

bool XInputController::connected() const { return tud_mounted(); }

void XInputController::changed() {
    _dirty = true;
    if (_autoSend) send();
}

void XInputController::press(uint8_t b) {
    if (b > DPAD_RIGHT) return;
    noInterrupts();
    uint16_t v = _report[2] | (_report[3] << 8);
    uint16_t n = v | BTN_MASK[b];
    _report[2] = n & 0xFF; _report[3] = n >> 8;
    interrupts();
    if (n != v) changed();
}

void XInputController::release(uint8_t b) {
    if (b > DPAD_RIGHT) return;
    noInterrupts();
    uint16_t v = _report[2] | (_report[3] << 8);
    uint16_t n = v & ~BTN_MASK[b];
    _report[2] = n & 0xFF; _report[3] = n >> 8;
    interrupts();
    if (n != v) changed();
}

void XInputController::setTrigger(uint8_t t, uint8_t v) {
    uint8_t& r = _report[t == TRIGGER_LEFT ? 4 : 5];
    if (r == v) return;
    r = v;
    changed();
}

static bool setAxis(uint8_t* r, int16_t v) {
    uint8_t lo = v & 0xFF, hi = (uint16_t)v >> 8;
    if (r[0] == lo && r[1] == hi) return false;
    r[0] = lo; r[1] = hi;
    return true;
}

void XInputController::setJoystickX(uint8_t j, int16_t x) {
    if (setAxis(&_report[(j == JOY_LEFT) ? 6 : 10], x)) changed();
}

void XInputController::setJoystickY(uint8_t j, int16_t y) {
    if (setAxis(&_report[(j == JOY_LEFT) ? 8 : 12], y)) changed();
}

bool XInputController::send() {
    if (!tud_mounted() || g_epIn == 0) return false;
    if (!usbd_edpt_claim(0, g_epIn)) return false;        // 上一包还没发完：保持 dirty，等 _reportSent 重发
    noInterrupts();
    memcpy(g_inBuf, _report, sizeof(g_inBuf));
    _dirty = false;
    interrupts();
    g_inBusy = true;
    return usbd_edpt_xfer(0, g_epIn, g_inBuf, sizeof(g_inBuf), false);
}

void XInputController::_reportSent() {
    if (_dirty) send();                                  // 补发期间累积的变化
}

void XInputController::_onOutReport(const uint8_t* d, uint16_t n) {
    if (n >= 5 && d[0] == 0x00 && d[1] == 0x08) {         // 震动
        _rumbleL = d[3]; _rumbleR = d[4];
        if (_recvCb) _recvCb((uint8_t)XInputReceiveType::Rumble);
    } else if (n >= 3 && d[0] == 0x01 && d[1] == 0x03) { // LED 模式
        _ledPattern = d[2];
        if (_recvCb) _recvCb((uint8_t)XInputReceiveType::LEDs);
    }
}
#endif
