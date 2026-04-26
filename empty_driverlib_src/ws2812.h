#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>
#include <stdbool.h>

// --- 硬體與緩衝區參數 ---
#define LED_NUM          120
#define BITS_PER_LED     24
#define RESET_BYTES      100

typedef struct { uint8_t r; uint8_t g; uint8_t b; } RGB_t;

// --- 全域變數引用 ---
extern const RGB_t RAINBOW_COLORS[7];
extern uint8_t gBrightness;
extern RGB_t gPixelColors[LED_NUM];

// --- 基礎驅動 API ---
void show(void);
void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b);
void clear(void);
RGB_t wheel(uint8_t pos);

// --- 特效庫 API (已編號排列) ---
void eff_00_static_rainbow_test(uint32_t hold_time_ms);
bool eff_01_comet_rainbow(void);                                      // 01. 彩虹彗星
void eff_02_stack_random(uint8_t r, uint8_t g, uint8_t b, uint32_t w); // 02. 隨機塊堆疊
bool eff_03_particle_collision(void);                                 // 03. 粒子碰撞
void eff_04_theater_trace(uint8_t spacing, uint32_t wait);            // 04. 劇院追蹤
void eff_05_theater_breathing(void);                                  // 05. 劇院呼吸
void eff_06_rainbow_brightness_flow(void);                            // 06. 隨動亮度彩虹流
void eff_07_breathing_rainbow_flow(void);                             // 07. 彩虹呼吸流
void eff_08_vintage_projector_with_noise(void);                       // 08. 復古藍色噪點放映機

#endif