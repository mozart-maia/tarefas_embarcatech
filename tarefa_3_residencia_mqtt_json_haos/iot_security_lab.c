// Bibliotecas necessárias
#include <string.h>                 // Para funções de string como strlen()
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "pico/stdlib.h"            // Biblioteca padrão do Pico (GPIO, tempo, etc.)
#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "pico/cyw43_arch.h"        // Driver WiFi para Pico W
#include "include/mpu6050.h"
#include "include/wifi_conn.h"      // Funções personalizadas de conexão WiFi
#include "include/mqtt_comm.h"      // Funções personalizadas para MQTT
#include "include/xor_cipher.h"     // Funções de cifra XOR

const char WIFI_SSID[] = "WIFI_SSID";
const char WIFI_PASSWORD[] = "WIFI_PASSWORD";

// Definições de GPIOs e endereço do MPU6050
#define MPU6050_ADDR 0x68
#define LED_VERDE 11  // Inclinação < 15°
#define LED_VERMELHO 13 // Inclinação > 30°
#define LED_AZUL 12  // 15° <= Inclinação <= 30°

float read_onboard_temperature()
{
    const float conversion_factor = 3.3f / (1 << 12); // Conversão de 12 bits para tensão
    adc_select_input(4);                              // Seleciona o canal do sensor de temperatura interno (canal 4)

    uint16_t raw_value = adc_read();               // Lê o valor cru do ADC
    float voltage = raw_value * conversion_factor; // Converte o valor cru para tensão

    // Fórmula para converter a tensão em temperatura (Celsius)
    return 27.0f - (voltage - 0.706f) / 0.001721f;
}


void ler_acelerometro(int16_t *ax, int16_t *ay, int16_t *az) {
    uint8_t buffer[6];
    i2c_write_blocking(i2c0, MPU6050_ADDR, (uint8_t[]){0x3B}, 1, true); // Registrador do acelerômetro
    i2c_read_blocking(i2c0, MPU6050_ADDR, buffer, 6, false);

    *ax = (buffer[0] << 8) | buffer[1];
    *ay = (buffer[2] << 8) | buffer[3];
    *az = (buffer[4] << 8) | buffer[5];
}

float calcular_inclinacao(int16_t ax, int16_t ay, int16_t az) {
    float ax_g = ax / 16384.0; // Converte para g
    float ay_g = ay / 16384.0;
    float az_g = az / 16384.0;

    float inclinacao = atan2(ax_g, sqrt(ay_g * ay_g + az_g * az_g)) * (180.0 / M_PI);
    return inclinacao;
}

void inicializar_leds() {
    gpio_init(LED_VERDE);
    gpio_set_dir(LED_VERDE, GPIO_OUT);
    gpio_put(LED_VERDE, 0);
}


int main() {
    // Inicializa todas as interfaces de I/O padrão (USB serial, etc.)
    printf("*** inicializando hardware ***\n");
    stdio_init_all();
    adc_init();
    adc_set_temp_sensor_enabled(true);
    printf("*** inicializando i2c e mpu e leds ***\n");
    mpu6050_setup_i2c();       // Configura barramento I2C
    mpu6050_reset();
    inicializar_leds();      
    int16_t accel[3], gyro[3], temp;
    printf("*** finalizou inicializacao ***\n");
    connect_to_wifi(WIFI_SSID,WIFI_PASSWORD);
    // Configura o cliente MQTT
    // Parâmetros: ID do cliente, IP do broker, usuário, senha
    mqtt_setup("pico_w_mozart", "200.137.1.176", "desafio05", "desafio05.laica");
    // Mensagem original a ser enviada
    char mensagem[400];    
    
    float read_temp = -1;
    float inclinacao = -1;
    char json_template[] = " {  \"team\": \"desafio05\",  \"device\": \"bitdoglab01_mozart\",  \"ip\": \"192.168.15.112\",   \"ssid\": \"VIVOFIBRA-71C8\",  \"sensor\": \"MPU-6050\",   \"data\": {    \"accel\": {       \"x\": %d,       \"y\": %d,       \"z\": %d },    \"gyro\": { \"x\": %d,  \"y\": %d, \"z\": %d }, \"temperature\": %.2f }, \"timestamp\": \"\" } \n";


    // Loop principal do programa
    while (true) {           
            mpu6050_read_raw(accel, gyro, &temp); // Armazena valores lidos nas variaveis
            printf("Aceleracao X: %d, Y: %d, Z: %d\n", accel[0], accel[1], accel[2]);
            inclinacao = calcular_inclinacao(accel[0], accel[1], accel[2]);
            printf("Inclinação no eixo X: %.2f graus\n", inclinacao);
            read_temp = read_onboard_temperature();

            sprintf(mensagem, json_template, accel[0], accel[1], accel[2], gyro[0], gyro[1], gyro[2], read_temp);
            printf("mensagem enviada: %s", mensagem);
            err_t status_envio_mqtt =  mqtt_comm_publish("ha/desafio05/mozart.maia/mpu6050", mensagem, strlen(mensagem));
            if (status_envio_mqtt == ERR_OK){
                gpio_put(LED_VERDE, 1);
                sleep_ms(100);
                gpio_put(LED_VERDE, 0);
            }  
            sleep_ms(10000);
    }
    return 0;
}


/*

Exemplo de json 
{
  "team": "desafio01",
  "device": "bitdoglab01_leo",
  "ip": "10.228.1.105",
  "ssid": "wIFRN-IoT",
  "sensor": "MPU-6050",
  "data": {
    "accel": {
      "x": -0.02,
      "y": 0.98,
      "z": 0.05
    },
    "gyro": {
      "x": 0.15,
      "y": -0.04,
      "z": 0.01
    },
    "temperature": 24.7
  },
  "timestamp": "2025-08-22T10:15:20"
}

*/