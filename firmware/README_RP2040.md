# RhythKey Pro 固件（RP2040-Zero 版）

## 编译
需要 arduino-cli（或 Arduino IDE）、arduino-pico 核心 6.x、FastLED 库。

```
arduino-cli config add board_manager.additional_urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core install rp2040:rp2040
arduino-cli lib install FastLED
arduino-cli compile -b rp2040:rp2040:waveshare_rp2040_zero --board-options usbstack=tinyusb -e firmware/rhythkeypro_fw
```
**必须选 USB Stack = Adafruit TinyUSB**（Arduino IDE：工具 → USB Stack），否则 `XInput.h` 会报错。

## 刷写
1. 按住 Zero 的 BOOT 键插 USB（或按住 BOOT 再点 RESET），出现 `RPI-RP2` 盘。
2. 把生成的 `.uf2` 拖进去。
3. 此后无需再按 BOOT：**长按 SW6（模式切换键）约 3 秒**会自动重启进入 BOOTSEL（见 `Config.h` 的 `bootselKey`）。固件没有串口，所以 IDE 的自动进入下载模式不可用。

## 引脚（GPIO 编号）与矩阵
按键矩阵 4 行 × 5 列，20 个输入（12 个键 + SW1~SW6 + 2 个编码器按下），全部带二极管。

| 功能 | GPIO |
|---|---|
| ROW0 / ROW1 / ROW2 / ROW3 | 9 / 10 / 11 / 3 |
| KI1 ~ KI5 | 8 / 6 / 5 / 7 / 4 |
| 编码器 1 A/B、2 A/B | 12 / 13 / 14 / 15 |
| WS2812 数据 LEDDATA00 | 1 |
| 电位器 POT1 / POT2 | 26 / 27（固件目前只用 POT1） |
| 空闲 | 0、2、28、29 |

矩阵位置与实物的对应（`Config.h` 里有同样的表）：

| | 列0 (KI1) | 列1 (KI2) | 列2 (KI3) | 列3 (KI4) | 列4 (KI5) |
|---|---|---|---|---|---|
| 行0 (ROW0) | 右菜单 | SW6 模式/BOOTSEL | SW4 → F2 | SW5 → F3 | 右绿 |
| 行1 (ROW1) | 编码器2 按下 → R3 | 右侧键 | 右下 | 右蓝 | 右红 |
| 行2 (ROW2) | 左侧键 | 左绿 | 左下 | 左蓝 | 左红 |
| 行3 (ROW3) | 左菜单 | SW2 亮度+ | SW3 → F1 | 编码器1 按下 → L3 | SW1 亮度- |

## 键盘（NKRO）
SW3 / SW4 / SW5 只发键盘 F1 / F2 / F3（不发 XInput）。编码器按下键在矩阵里（行3列3 / 行1列0），发 XInput L3 / R3。
映射在 `Config.h` 的 `keyboardMap`，HID 用法码常量在 `UsbKeyboard.h`。键盘是 15 字节位图报告（修饰键 + 用法码 0x04~0x73）。

## XInput 兼容层
`XInput.h/.cpp` 是在 Adafruit TinyUSB 栈上自写的 Xbox 360 手柄设备（VID 045E / PID 028E，无 CDC 串口），
接口模仿 ArduinoXInput。设备是复合设备（接口 0 = XInput，接口 1 = HID 键盘），VID/PID 在 `Config.h`，
Windows 通过 MS OS 2.0 描述符（兼容 ID XUSB10）把 XUSB 驱动绑到接口 0。实现参照 GP2040-CE 的 XInputDriver（MIT）。
