#include <stdio.h>
#include "pico/stdlib.h"
#include "u8g2.h"

// Declaração da função externa (definida em inc/u8x8_gpio_and_delay_pico.c)
uint8_t u8x8_gpio_and_delay_pico(u8x8_t *u8x8, uint8_t msg, uint8_t arg_int, void *arg_ptr);

u8g2_t u8g2;

int main() {
    stdio_init_all();
    sleep_ms(2000);
    
    printf("Iniciando display SSD1306...\n");

    // Configura o display - usando _f para buffer completo
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(
        &u8g2,
        U8G2_R0,
        u8x8_byte_sw_i2c,
        u8x8_gpio_and_delay_pico
    );

    u8g2_InitDisplay(&u8g2);
    u8g2_SetPowerSave(&u8g2, 0);
    
    printf("Display inicializado!\n");

    uint8_t x = 0;
    bool moving_right = true;

    while (1) {
        u8g2_ClearBuffer(&u8g2);
        
        // Desenha borda
        u8g2_DrawFrame(&u8g2, 0, 0, 128, 64);
        
        // Desenha quadrado animado
        u8g2_DrawBox(&u8g2, x, 20, 20, 20);
        
        // Desenha alguns círculos fixos
        u8g2_DrawCircle(&u8g2, 30, 50, 8, U8G2_DRAW_ALL);
        u8g2_DrawCircle(&u8g2, 64, 50, 8, U8G2_DRAW_ALL);
        u8g2_DrawCircle(&u8g2, 98, 50, 8, U8G2_DRAW_ALL);
        
        // Desenha linha no topo
        u8g2_DrawLine(&u8g2, 5, 10, 123, 10);
        
        u8g2_SendBuffer(&u8g2);
        
        // Anima o quadrado
        if (moving_right) {
            x += 2;
            if (x >= 108) moving_right = false;
        } else {
            x -= 2;
            if (x <= 0) moving_right = true;
        }
        
        sleep_ms(50);
    }
}