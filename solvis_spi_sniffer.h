#pragma once

#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <vector>
#include <cstring>

static const char *const TAG_SPI = "SolvisSPISniffer";
#define SPI_BUFFER_SIZE 256

#define CS_PIN GPIO_NUM_5
#define CLK_PIN GPIO_NUM_23
#define MOSI_PIN GPIO_NUM_18

class SolvisSPISniffer {
 public:
  static bool has_new_data;
  static std::vector<uint8_t> rx_data;
  static esp_timer_handle_t cs_timer;
  static volatile uint32_t isr_clk_count;
  static volatile uint32_t isr_mosi_count;

  static void clk_isr_handler(void* arg) {
    isr_clk_count++;
    gpio_set_level(CS_PIN, 0); // CS aktiv (LOW)
    esp_timer_stop(cs_timer);
    esp_timer_start_once(cs_timer, 120); // 120 µs Timeout für Taktpause
  }

  static void mosi_isr_handler(void* arg) {
    isr_mosi_count++;
  }

  static void timer_callback(void* arg) {
    gpio_set_level(CS_PIN, 1); // CS inaktiv (HIGH) -> Transaktionsende
  }

  static void init() {
    ESP_LOGI(TAG_SPI, "==================================================");
    ESP_LOGI(TAG_SPI, "Initialisiere SPI-Slave Sniffer (Mode 1: CPOL=0, CPHA=1)...");
    ESP_LOGI(TAG_SPI, "==================================================");

    // CS Pin vorbereiten
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_INPUT_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << CS_PIN);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);
    gpio_set_level(CS_PIN, 1);

    // Timer vorbereiten
    esp_timer_create_args_t timer_args = {};
    timer_args.callback = &timer_callback;
    timer_args.name = "spi_cs_timer";
    esp_timer_create(&timer_args, &cs_timer);

    // SPI Bus konfigurieren
    spi_bus_config_t buscfg = {};
    buscfg.mosi_io_num = MOSI_PIN;
    buscfg.miso_io_num = -1;
    buscfg.sclk_io_num = CLK_PIN;
    buscfg.quadwp_io_num = -1;
    buscfg.quadhd_io_num = -1;
    buscfg.max_transfer_sz = SPI_BUFFER_SIZE;

    spi_slave_interface_config_t slvcfg = {};
    slvcfg.spics_io_num = CS_PIN;
    slvcfg.flags = 0;
    slvcfg.queue_size = 2;
    slvcfg.mode = 1; // SPI Mode 1: Abtastung auf der fallenden Taktflanke!

    esp_err_t ret = spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
      ESP_LOGE(TAG_SPI, "Fehler bei spi_slave_initialize: %d", ret);
      return;
    }

    // Interrupts einrichten
    gpio_install_isr_service(0);
    gpio_set_intr_type(CLK_PIN, GPIO_INTR_NEGEDGE);
    gpio_isr_handler_add(CLK_PIN, clk_isr_handler, NULL);

    gpio_set_intr_type(MOSI_PIN, GPIO_INTR_ANYEDGE);
    gpio_isr_handler_add(MOSI_PIN, mosi_isr_handler, NULL);

    ESP_LOGI(TAG_SPI, "SPI-Slave Sniffer (Mode 1) bereit! Starte Task...");

    xTaskCreatePinnedToCore(
        SolvisSPISniffer::spi_slave_task,
        "spi_slave_task",
        4096,
        NULL,
        configMAX_PRIORITIES - 1,
        NULL,
        1
    );
  }

  static void spi_slave_task(void *pvParameters) {
    WORD_ALIGNED_ATTR uint8_t recvbuf[SPI_BUFFER_SIZE];
    spi_slave_transaction_t t;
    memset(&t, 0, sizeof(t));

    while (1) {
      memset(recvbuf, 0, SPI_BUFFER_SIZE);
      t.length = SPI_BUFFER_SIZE * 8;
      t.rx_buffer = recvbuf;
      t.tx_buffer = NULL;

      esp_err_t ret = spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);
      if (ret == ESP_OK) {
        size_t bytes_received = t.trans_len / 8;
        if (bytes_received > 0) {
          rx_data.assign(recvbuf, recvbuf + bytes_received);
          has_new_data = true;
        }
      }
    }
  }

  static bool has_new_frame() {
    return has_new_data;
  }

  static std::vector<uint8_t> get_last_frame() {
    has_new_data = false;
    return rx_data;
  }
};

bool SolvisSPISniffer::has_new_data = false;
std::vector<uint8_t> SolvisSPISniffer::rx_data;
esp_timer_handle_t SolvisSPISniffer::cs_timer = NULL;
volatile uint32_t SolvisSPISniffer::isr_clk_count = 0;
volatile uint32_t SolvisSPISniffer::isr_mosi_count = 0;
