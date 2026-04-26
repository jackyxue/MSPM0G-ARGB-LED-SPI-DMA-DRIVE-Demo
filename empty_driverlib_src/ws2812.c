#include "ws2812.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "ti_msp_dl_config.h"

// --- 顏色順序定義 ---
#define COLOR_ORDER_RGB    0
#define COLOR_ORDER_GRB    1
#define COLOR_ORDER_BRG    2
#define CURRENT_COLOR_ORDER    COLOR_ORDER_GRB // 使用您設定的 GRB 順序

const RGB_t RAINBOW_COLORS[7] = {
    {255, 0, 0},    // 0: Red
    {255, 45, 0},   // 1: Orange (修正先前偏黃的問題)
    {255, 200, 0},  // 2: Yellow
    {0, 255, 0},    // 3: Green
    {0, 0, 130},    // 4: Blue (從 220 降至 160，呈現更深沉、飽和的純藍色)
    {30, 0, 180},   // 5: Indigo (大幅降低紅色 R:75->30，降低藍色讓它更深)
    {130, 0, 200}   // 6: Violet (保持明顯的紫紅色感，與靛色區隔)
};

uint8_t gBrightness = 150;
RGB_t gPixelColors[LED_NUM];
__attribute__((aligned(4))) uint8_t gLEDBuffer[(LED_NUM * BITS_PER_LED) + RESET_BYTES];

extern void Push_LED_Data_via_DMA(void);

// ===========================================
// 基礎工具函式
// ===========================================
void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) {
    if (n < LED_NUM) {
        gPixelColors[n].r = r; gPixelColors[n].g = g; gPixelColors[n].b = b;
    }
}

void clear(void) { memset(gPixelColors, 0, sizeof(gPixelColors)); }

void show(void) {
    uint32_t p = 0;
    for (int i = 0; i < LED_NUM; i++) {
        uint8_t r = (gPixelColors[i].r * gBrightness) >> 8;
        uint8_t g = (gPixelColors[i].g * gBrightness) >> 8;
        uint8_t b = (gPixelColors[i].b * gBrightness) >> 8;
        uint32_t color_val;

        // 根據宏定義決定顏色填充順序
        #if (CURRENT_COLOR_ORDER == COLOR_ORDER_GRB)
            color_val = (g << 16) | (r << 8) | b;
        #elif (CURRENT_COLOR_ORDER == COLOR_ORDER_RGB)
            color_val = (r << 16) | (g << 8) | b;
        #elif (CURRENT_COLOR_ORDER == COLOR_ORDER_BRG)
            color_val = (b << 16) | (r << 8) | g;
        #endif

        for (int bit = 23; bit >= 0; bit--) {
            gLEDBuffer[p++] = (color_val & (1 << bit)) ? 0xFE : 0x40;
        }
    }
    memset(&gLEDBuffer[p], 0x00, RESET_BYTES);
    Push_LED_Data_via_DMA();
}

RGB_t wheel(uint8_t pos) {
    RGB_t c;
    if (pos < 85) { c.r = pos * 3; c.g = 255 - pos * 3; c.b = 0; }
    else if (pos < 170) { pos -= 85; c.r = 255 - pos * 3; c.g = 0; c.b = pos * 3; }
    else { pos -= 170; c.r = 0; c.g = pos * 3; c.b = 255 - pos * 3; }
    return c;
}


// ============================================================
// [ NEW FUNCTION ]: Static Rainbow Demo (維護性考量，將邏輯封裝)
// ============================================================
void eff_00_static_rainbow_test(uint32_t hold_time_ms) {
    const char* color_names[] = {"RED", "ORANGE", "YELLOW", "GREEN", "BLUE", "INDIGO", "VIOLET"};
    
    UART_printf(">>> [STAGE 0] STATIC RAINBOW TEST\r\n");
    
    for (int i = 0; i < 7; i++) {
        UART_printf("    Showing: %s\r\n", color_names[i]);
        
        // 設定所有 LED
        for (int n = 0; n < LED_NUM; n++) {
            setPixelColor(n, RAINBOW_COLORS[i].r, RAINBOW_COLORS[i].g, RAINBOW_COLORS[i].b);
        }
        show();
        
        // 根據傳入的時間延遲 (1ms 於 80MHz 約為 80000 cycles)
        for(uint32_t t = 0; t < hold_time_ms; t++) {
            delay_cycles(80000); 
        }
    }
}

// ============================================================================
// [ 特效 01 ]: 動態彩虹彗星 (速度隨每一圈循環自動加減速)
// ============================================================================
bool eff_01_comet_rainbow(void) {
    static int head = 0; static int color_idx = 0;
    static uint32_t cur_delay = 8000000; static bool faster = true;
    const uint32_t MAX_D = 1000000, MIN_D = 8000000, STEP = 200000;
    uint8_t fade = (cur_delay < 3000000) ? 210 : 190;
    for (int i = 0; i < LED_NUM; i++) {
        gPixelColors[i].r = (gPixelColors[i].r * fade) >> 8;
        gPixelColors[i].g = (gPixelColors[i].g * fade) >> 8;
        gPixelColors[i].b = (gPixelColors[i].b * fade) >> 8;
    }
    setPixelColor(head, RAINBOW_COLORS[color_idx].r, RAINBOW_COLORS[color_idx].g, RAINBOW_COLORS[color_idx].b);
    show();
    if (++head >= LED_NUM) { head = 0; color_idx = (color_idx + 1) % 7; }
    if (faster) { if (cur_delay > MAX_D) cur_delay -= STEP; else faster = false; }
    else { if (cur_delay < MIN_D) cur_delay += STEP; else faster = true; }
    delay_cycles(cur_delay);
    return (head == 0);
}

// ============================================================================
// [ 特效 02 ]: 隨機塊堆疊 (方塊由頂部掉落至底部堆疊)
// ============================================================================
void eff_02_stack_random(uint8_t r, uint8_t g, uint8_t b, uint32_t wait) {
    uint8_t map[LED_NUM]; memset(map, 0, sizeof(map)); int count = 0;
    while (count < LED_NUM) {
        int b_size = (rand() % 7) + 1;
        if (count + b_size > LED_NUM) b_size = LED_NUM - count;
        int target = LED_NUM - count - b_size;
        for (int j = 0; j <= target; j++) {
            clear();
            for (int k = 0; k < LED_NUM; k++) if (map[k]) setPixelColor(k, r, g, b);
            for (int s = 0; s < b_size; s++) setPixelColor(j + s, r, g, b);
            show(); delay_cycles(wait);
        }
        for (int s = 0; s < b_size; s++) map[target + s] = 1;
        count += b_size;
    }
}

// ============================================================================
// [ 特效 03 ]: 高階粒子碰撞 (模擬兩顆粒子相撞後產生爆炸白光)
// ============================================================================
bool eff_03_particle_collision(void) {
    static float posL = 0.0f, posR = (float)(LED_NUM - 1), current_vel = 0.15f; 
    static bool is_exploding = false; static uint8_t flash_intensity = 0;
    static RGB_t colL, colR; static bool initialized = false;
    if (!initialized) { colL = RAINBOW_COLORS[rand() % 7]; colR = RAINBOW_COLORS[rand() % 7]; initialized = true; }
    for (int i = 0; i < LED_NUM; i++) {
        gPixelColors[i].r = (gPixelColors[i].r * 150) >> 8;
        gPixelColors[i].g = (gPixelColors[i].g * 150) >> 8;
        gPixelColors[i].b = (gPixelColors[i].b * 150) >> 8;
    }
    if (!is_exploding) {
        current_vel += 0.012f; posL += current_vel; posR -= current_vel;
        if ((int)posL < LED_NUM) setPixelColor((int)posL, colL.r, colL.g, colL.b);
        if ((int)posR >= 0)      setPixelColor((int)posR, colR.r, colR.g, colR.b);
        if (posL >= posR) { is_exploding = true; flash_intensity = 255; }
    } else {
        int center = (int)((posL + posR) / 2);
        for (int i = -4; i <= 4; i++) {
            int p = center + i;
            if (p >= 0 && p < LED_NUM) setPixelColor(p, flash_intensity, flash_intensity, flash_intensity);
        }
        flash_intensity = (flash_intensity * 160) >> 8; 
        if (flash_intensity < 5) {
            is_exploding = false; posL = 0.0f; posR = (float)(LED_NUM - 1);
            current_vel = 0.15f; initialized = false; return true; 
        }
    }
    show(); delay_cycles(1200000); return false;
}

// ============================================================================
// [ 特效 04 ]: 劇院彩虹追蹤 (跑馬燈效果)
// ============================================================================
void eff_04_theater_trace(uint8_t spacing, uint32_t wait) {
    static uint8_t offset = 0, color_idx = 0; static int step_count = 0;
    clear(); RGB_t c = RAINBOW_COLORS[color_idx];
    for (int i = 0; i < LED_NUM; i++) if ((i + offset) % spacing == 0) setPixelColor(i, c.r, c.g, c.b);
    show(); delay_cycles(wait);
    if (++offset >= spacing) offset = 0;
    if (++step_count >= (LED_NUM * 2)) { step_count = 0; color_idx = (color_idx + 1) % 7; }
}

// ============================================================================
// [ 特效 05 ]: 劇院彩虹呼吸 (全燈條同步呼吸換色)
// ============================================================================
void eff_05_theater_breathing(void) {
    static int16_t br = 0; static int8_t step = 3;
    static uint8_t color_idx = 0, breath_count = 0;
    RGB_t c = RAINBOW_COLORS[color_idx];
    for (int i = 0; i < LED_NUM; i++) setPixelColor(i, (c.r * br) >> 8, (c.g * br) >> 8, (c.b * br) >> 8);
    show(); delay_cycles(1500000);
    br += step;
    if (br >= 255) { br = 255; step = -4; delay_cycles(1000000); } 
    else if (br <= 0) {
        br = 0; step = 3; delay_cycles(2000000);
        if (++breath_count >= 3) { breath_count = 0; color_idx = (color_idx + 1) % 7; }
    }
} 

// ============================================================================
// [ 特效 06 ]: 隨動亮度彩虹流 (光脈衝隨位置移動)
// ============================================================================
void eff_06_rainbow_brightness_flow(void) {
    static uint8_t color_offset = 0, bright_offset = 0;
    for (int i = 0; i < LED_NUM; i++) {
        uint8_t hue = (i * 256 / LED_NUM) + color_offset;
        RGB_t raw_color = wheel(hue);
        uint8_t pixel_bright_phase = (i * 256 / LED_NUM) + bright_offset;
        uint8_t local_br = (pixel_bright_phase < 128) ? pixel_bright_phase * 2 : 255 - ((pixel_bright_phase - 128) * 2);
        if (local_br < 15) local_br = 15;
        setPixelColor(i, (raw_color.r * local_br) >> 8, (raw_color.g * local_br) >> 8, (raw_color.b * local_br) >> 8);
    }
    show(); color_offset += 1; bright_offset += 2; delay_cycles(2000000);
}

// ============================================================================
// [ 特效 07 ]: 彩虹呼吸流動 (結合全域呼吸與局部流動)
// ============================================================================
void eff_07_breathing_rainbow_flow(void) {
    static uint8_t flow_offset = 0; static int16_t breath_val = 0; static int8_t breath_dir = 2;
    breath_val += breath_dir;
    if (breath_val >= 255) { breath_val = 255; breath_dir = -2; } 
    else if (breath_val <= 30) { breath_val = 30; breath_dir = 2; }
    for (int i = 0; i < LED_NUM; i++) {
        uint8_t hue = (i * 256 / LED_NUM) + flow_offset;
        RGB_t raw_color = wheel(hue);
        setPixelColor(i, (raw_color.r * breath_val) >> 8, (raw_color.g * breath_val) >> 8, (raw_color.b * breath_val) >> 8);
    }
    show(); flow_offset += 1; delay_cycles(3000000);
}

// ============================================================================
// [ 特效 08 ]: 復古藍色放映機 (帶有 25% 隨機噪點模擬)
// ============================================================================
void eff_08_vintage_projector_with_noise(void) {
    uint8_t global_bright = 40 + (rand() % 80); 
    for (int i = 0; i < LED_NUM; i++) {
        if ((rand() % 100) < 25) { setPixelColor(i, 0, 0, 0); continue; }
        uint8_t r = 0, g = (global_bright * 60) >> 8, b = global_bright, flicker = rand() % 30;
        setPixelColor(i, r, (g > flicker) ? g - flicker : 0, (b > flicker) ? b - flicker : 0);
    }
    show(); delay_cycles(2500000 + (rand() % 1000000)); 
}