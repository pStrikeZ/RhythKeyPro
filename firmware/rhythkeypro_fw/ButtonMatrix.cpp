#include "ButtonMatrix.h"

ButtonMatrix::ButtonMatrix() {
    // 初始化按钮状态（低电平有效，初始为 HIGH）
    memset(buttonState, HIGH, sizeof(buttonState));
    memset(prevButtonState, HIGH, sizeof(prevButtonState));
}

void ButtonMatrix::begin() {
    // 初始化行引脚为输出
    for (uint8_t i = 0; i < MATRIX_ROWS; i++) {
        pinMode(hardwareConfig.pins.row[i], OUTPUT);
    }

    // 初始化列引脚为输入上拉
    for (uint8_t i = 0; i < MATRIX_COLS; i++) {
        pinMode(hardwareConfig.pins.col[i], INPUT_PULLUP);
    }
}

void ButtonMatrix::scan() {
    // 保存上一帧状态
    memcpy(prevButtonState, buttonState, sizeof(buttonState));

    // 扫描所有行
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        scanRow(row);
    }
}

void ButtonMatrix::scanRow(uint8_t rowIndex) {
    // 设置所有行为高电平
    for (uint8_t i = 0; i < MATRIX_ROWS; i++) {
        digitalWrite(hardwareConfig.pins.row[i], HIGH);
    }

    // 当前行设为低电平
    digitalWrite(hardwareConfig.pins.row[rowIndex], LOW);
    delayMicroseconds(10); // RP2040 很快，等行线和内部上拉稳定后再读列

    // 扫描所有列
    for (uint8_t col = 0; col < MATRIX_COLS; col++) {
        buttonState[rowIndex][col] = digitalRead(hardwareConfig.pins.col[col]);
    }
}