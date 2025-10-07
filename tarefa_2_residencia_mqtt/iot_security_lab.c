// Bibliotecas necessárias
#include <string.h>                 // Para funções de string como strlen()
#include "pico/stdlib.h"            // Biblioteca padrão do Pico (GPIO, tempo, etc.)
#include "pico/cyw43_arch.h"        // Driver WiFi para Pico W
#include "include/wifi_conn.h"      // Funções personalizadas de conexão WiFi
#include "include/mqtt_comm.h"      // Funções personalizadas para MQTT
#include "include/xor_cipher.h"     // Funções de cifra XOR
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "hardware/adc.h"


// pino led central azul
const uint led_pin_green = 11;

// config joystick
const int VRX = 27;          // Pino de leitura do eixo X do joystick (conectado ao ADC)
const int VRY = 26;          // Pino de leitura do eixo Y do joystick (conectado ao ADC)
const int ADC_CHANNEL_0 = 0; // Canal ADC para o eixo X do joystick
const int ADC_CHANNEL_1 = 1; // Canal ADC para o eixo Y do joystick
const int SW = 22;           // Pino de leitura do botão do joystick
uint16_t vrx_value, vry_value, sw_value; // valores que guardam posicao do joystick e valor do botão


void joystick_setup() {
    // Inicializa o ADC e os pinos de entrada analógica
    adc_init();         // Inicializa o módulo ADC
    adc_gpio_init(VRX); // Configura o pino VRX (eixo X) para entrada ADC
    adc_gpio_init(VRY); // Configura o pino VRY (eixo Y) para entrada ADC
  
    // Inicializa o pino do botão do joystick
    gpio_init(SW);             // Inicializa o pino do botão
    gpio_set_dir(SW, GPIO_IN); // Configura o pino do botão como entrada
    gpio_pull_up(SW);          // Ativa o pull-up no pino do botão para evitar flutuações
}

void joystick_read_axis_and_button(uint16_t *vrx_value, uint16_t *vry_value, uint16_t *sw_value) {
    // Leitura do valor do eixo X do joystick
    adc_select_input(ADC_CHANNEL_1); // Seleciona o canal ADC para o eixo X
    sleep_us(2);                     // Pequeno delay para estabilidade
    *vrx_value = adc_read();         // Lê o valor do eixo X (0-4095)
  
    // Leitura do valor do eixo Y do joystick
    adc_select_input(ADC_CHANNEL_0); // Seleciona o canal ADC para o eixo Y
    sleep_us(2);                     // Pequeno delay para estabilidade
    *vry_value = adc_read();
    *sw_value = gpio_get(SW);
}

void reading_joystick() {
    joystick_read_axis_and_button(&vrx_value, &vry_value, &sw_value);

    if (4050 < vrx_value) {
        char mensagem[] = "Direita";
        printf("mensagem enviada: %s\n", mensagem);
        mqtt_comm_publish("ha/desafio05/mozart.maia/joy", mensagem, strlen(mensagem));
        gpio_put(led_pin_green, 1);
        sleep_ms(100);
        gpio_put(led_pin_green, 0);
    }
    if (50 > vrx_value) {
        char mensagem[] = "Esquerda";
        printf("mensagem enviada: %s\n", mensagem);
        mqtt_comm_publish("ha/desafio05/mozart.maia/joy", mensagem, strlen(mensagem));
        gpio_put(led_pin_green, 1);
        sleep_ms(100);
        gpio_put(led_pin_green, 0);
    }
    if (50 > vry_value) {
        char mensagem[] = "Baixo";
        printf("mensagem enviada: %s\n", mensagem);
        mqtt_comm_publish("ha/desafio05/mozart.maia/joy", mensagem, strlen(mensagem));
        gpio_put(led_pin_green, 1);
        sleep_ms(100);
        gpio_put(led_pin_green, 0);
    }
    if (4050 < vry_value) {
        char mensagem[] = "Cima";
        printf("mensagem enviada: %s\n", mensagem);
        mqtt_comm_publish("ha/desafio05/mozart.maia/joy", mensagem, strlen(mensagem));
        gpio_put(led_pin_green, 1);
        sleep_ms(100);
        gpio_put(led_pin_green, 0);
    }
}


float read_onboard_temperature()
{
    const float conversion_factor = 3.3f / (1 << 12); // Conversão de 12 bits para tensão
    adc_select_input(4);                              // Seleciona o canal do sensor de temperatura interno (canal 4)

    uint16_t raw_value = adc_read();               // Lê o valor cru do ADC
    float voltage = raw_value * conversion_factor; // Converte o valor cru para tensão

    // Fórmula para converter a tensão em temperatura (Celsius)
    return 27.0f - (voltage - 0.706f) / 0.001721f;
}


int main() {
    // Inicializa todas as interfaces de I/O padrão (USB serial, etc.)
    stdio_init_all();
    joystick_setup();
    adc_init();
    adc_set_temp_sensor_enabled(true);
    gpio_init(led_pin_green);
    gpio_set_dir(led_pin_green, GPIO_OUT);
    

    connect_to_wifi("WIFI_SSID", "WIFI_PASSWORD");

    // Configura o cliente MQTT
    // Parâmetros: ID do cliente, IP do broker, usuário, senha
    mqtt_setup("Maia", "200.137.1.176", "desafio05", "desafio05.laica");

    // Mensagem original a ser enviada
    char mensagem[10];    
    int half_min = 10;
    float read_temp = -1;

    // Loop principal do programa
    while (true) {
        half_min = half_min -1;
        if (half_min < 1){
            read_temp = read_onboard_temperature();
            sprintf(mensagem, "%d\n", (int)read_temp);
            printf("mensagem enviada: %s", mensagem);
            mqtt_comm_publish("ha/desafio05/mozart.maia/temp", mensagem, strlen(mensagem));
            gpio_put(led_pin_green, 1);
            sleep_ms(100);
            gpio_put(led_pin_green, 0);
            half_min = 120;

        }
        reading_joystick();        
        sleep_ms(250);
    }
    return 0;
}
