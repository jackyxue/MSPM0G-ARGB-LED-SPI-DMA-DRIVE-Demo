 #include "ti_msp_dl_config.h"
#include "ws2812.h"
#include <stdio.h>
#include <stdarg.h>

// --- Application Definitions ---
#define APP_VERSION             "V_0.0.1"

// ANSI Escape Codes for Terminal Control
#define CONSOLE_CLEAN_SCREEN    "\033[2J\033[H"  // [2J: Clear entire screen, [H: Move cursor to home

// UART helper function for formatted output
void UART_printf(const char *format, ...) {
    char buffer[128];
    va_list args; 
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    for (int i = 0; buffer[i] != '\0'; i++) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, buffer[i]);
    }
}

int main(void) {
    // 1. Hardware System Initialization (80MHz)
    SYSCFG_DL_init();
    
    // 2. Initialize Seed for Random Effects (e.g., Stacking/Noise)
    srand(12345); 
    
    // 3. Startup delay to ensure hardware and power stability
    delay_cycles(40000000);

    // 4. Clean Terminal Screen and print startup information
    UART_printf(CONSOLE_CLEAN_SCREEN);
    UART_printf("==========================================\r\n");
    UART_printf("   TI MSPM0G ARGB LED Controller Demo\r\n");
    UART_printf("   Version: %s\r\n", APP_VERSION);
    UART_printf("   Platform: TI MSPM0G3507 (80MHz)\r\n");
    UART_printf("   Status: Initialization Complete\r\n");
    UART_printf("==========================================\r\n");

    while (1) {

        // --- 00. 靜態測試 (每個顏色顯示 2000ms = 2秒) ---
        eff_00_static_rainbow_test(2000);

        // --- Effect 01: Dynamic Comet ---
        UART_printf(">>> [MODE 01] DYNAMIC COMET RAINBOW\r\n");
        for (int i = 0; i < 650; i++) {
            eff_01_comet_rainbow();
        }

        // --- Effect 02: Random Block Stack ---
        UART_printf(">>> [MODE 02] RANDOM BLOCK STACK\r\n");
        for (int i = 0; i < 2; i++) {
            // Using rainbow colors index for stacking
            eff_02_stack_random(RAINBOW_COLORS[i%7].r, RAINBOW_COLORS[i%7].g, RAINBOW_COLORS[i%7].b, 300000);
        }

        // --- Effect 03: Particle Collision ---
        UART_printf(">>> [MODE 03] PARTICLE COLLISION\r\n");
        int collisions = 0;
        while (collisions < 10) {
            if (eff_03_particle_collision()) {
                collisions++;
            }
        }

        // --- Effect 04: Theater Trace ---
        UART_printf(">>> [MODE 04] THEATER TRACE\r\n");
        for (int i = 0; i < 900; i++) {
            eff_04_theater_trace(4, 2500000);
        }

        // --- Effect 05: Theater Breathing ---
        UART_printf(">>> [MODE 05] THEATER BREATHING\r\n");
        for (int i = 0; i < 1500; i++) {
            eff_05_theater_breathing();
        }

        // --- Effect 06: Dynamic Brightness Rainbow Flow ---
        UART_printf(">>> [MODE 06] DYNAMIC BRIGHTNESS RAINBOW FLOW\r\n");
        for (int i = 0; i < 1200; i++) {
            eff_06_rainbow_brightness_flow();
        }

        // --- Effect 07: Breathing Rainbow Flow ---
        UART_printf(">>> [MODE 07] BREATHING RAINBOW FLOW\r\n");
        for (int i = 0; i < 1000; i++) {
            eff_07_breathing_rainbow_flow();
        }

        // --- Effect 08: Vintage Blue Projector ---
        UART_printf(">>> [MODE 08] VINTAGE PROJECTOR (BLUE NOISE)\r\n");
        for (int i = 0; i < 900; i++) {
            eff_08_vintage_projector_with_noise();
        }

        UART_printf("\r\n>>> ALL EFFECTS COMPLETED. RESTARTING SEQUENCE...\r\n\n");
    }
}