#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_timer.h"

#define BUZZER_PIN   GPIO_NUM_22
#define LED          GPIO_NUM_21
#define BOTAO        GPIO_NUM_19

const gpio_num_t SEG_PINS[7] = {13, 12, 14, 27, 26, 25, 33};
const gpio_num_t DIG_PINS[4] = {2, 4, 5, 18};

const int DIGITOS[10][7] = {
  {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1},
  {0,1,1,0,0,1,1}, {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0},
  {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
};

unsigned long t0 = 0, tAtual = 0;
bool rodando = false;
int alvo = 5000, margem = 100, botaoAnt = 1;

void mostrarNumero(int n) {
  for (int i = 0; i < 7; i++)
    gpio_set_level(SEG_PINS[i], !DIGITOS[n][i]);
}

void atualizarDisplay(int v) {
  if (v > 9999) v = 9999;
  int d[4] = { (v/1000)%10, (v/100)%10, (v/10)%10, v%10 };

  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 4; j++) gpio_set_level(DIG_PINS[j], 0);
    for (int j = 0; j < 7; j++) gpio_set_level(SEG_PINS[j], 1);
    gpio_set_level(DIG_PINS[i], 1);
    mostrarNumero(d[i]);
    vTaskDelay(pdMS_TO_TICKS(3));
  }
}

void buzzerInit() {
  ledc_timer_config_t t = {
    .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT,
    .timer_num = LEDC_TIMER_0, .freq_hz = 2000, .clk_cfg = LEDC_AUTO_CLK
  };
  ledc_timer_config(&t);

  ledc_channel_config_t c = {
    .gpio_num = BUZZER_PIN, .speed_mode = LEDC_LOW_SPEED_MODE,
    .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0,
    .duty = 0, .hpoint = 0
  };
  ledc_channel_config(&c);
}

void buzzerTocar(int f, int dur) {
  ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, f);
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
  vTaskDelay(pdMS_TO_TICKS(dur));
  ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
  ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void app_main(void) {
  for (int i = 0; i < 7; i++) gpio_set_direction(SEG_PINS[i], GPIO_MODE_OUTPUT);
  for (int i = 0; i < 4; i++) gpio_set_direction(DIG_PINS[i], GPIO_MODE_OUTPUT);
  gpio_set_direction(LED, GPIO_MODE_OUTPUT);
  gpio_set_direction(BOTAO, GPIO_MODE_INPUT);
  gpio_pullup_en(BOTAO);

  buzzerInit();
  atualizarDisplay(0);
  printf("Jogo de Precisão Iniciado!\n");

  while (1) {
    int leitura = gpio_get_level(BOTAO);

    if (!leitura && botaoAnt) {
      vTaskDelay(pdMS_TO_TICKS(50));
      if (!rodando) {
        rodando = true;
        t0 = esp_timer_get_time() / 1000;
        gpio_set_level(LED, 0);
        printf("Iniciado!\n");
        buzzerTocar(1200, 80);
      } else {
        rodando = false;
        unsigned long tFinal = (esp_timer_get_time() / 1000) - t0;
        printf("Parado em: %lu ms\n", tFinal);

        if (tFinal >= alvo - margem && tFinal <= alvo + margem) {
          gpio_set_level(LED, 1);
          buzzerTocar(1500, 300);
          printf("ACERTOU!\n");
        } else {
          buzzerTocar(400, 300);
          printf("Errou!\n");
        }
      }
    }
    botaoAnt = leitura;
    if (rodando) tAtual = (esp_timer_get_time() / 1000) - t0;
    atualizarDisplay(tAtual);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
