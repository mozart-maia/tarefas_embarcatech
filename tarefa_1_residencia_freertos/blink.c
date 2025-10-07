#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include "hardware/adc.h"
#include "pico/stdlib.h"

// pino led central azul
const uint led_pin_blue = 12;

// config joystick
const int VRX = 26;          // Pino de leitura do eixo X do joystick (conectado ao ADC)
const int VRY = 27;          // Pino de leitura do eixo Y do joystick (conectado ao ADC)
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

void vBlinkTask()
{
    for (;;)
    {

        gpio_put(led_pin_blue, 1);
        vTaskDelay(50);
        gpio_put(led_pin_blue, 0);
        vTaskDelay(950);
        // printf("Blinking\n");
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

void vSensorTask(void *pvParameters)
{
    float sensorData = 0;
    for (;;)
    {
        sensorData = read_onboard_temperature();
        printf("\nTemperatura lida: %f Celsius \n", sensorData);
        vTaskDelay(1000 / portTICK_PERIOD_MS);             // Simula coleta a cada 1s
    }
}

void vJoystickTask()
{
    for (;;)
    {
        joystick_read_axis_and_button(&vrx_value, &vry_value, &sw_value);
        vTaskDelay(250);
        printf("\nLeitura de joystick - x: %d | y: %d | btn: %d \n", vrx_value, vry_value, sw_value);
    }
}

void main()
{
    // inicialização de pinos
    stdio_init_all();
    joystick_setup();
    adc_init();
    adc_set_temp_sensor_enabled(true);
    gpio_init(led_pin_blue);
    gpio_set_dir(led_pin_blue, GPIO_OUT);

    xTaskCreate(vBlinkTask, "Blink Task", 128, NULL, 1, NULL);
    xTaskCreate(vSensorTask, "Sensor Temp Task", 128, NULL, 1, NULL);
    xTaskCreate(vJoystickTask, "Joystick Task", 128, NULL, 1, NULL);

    vTaskStartScheduler();
}