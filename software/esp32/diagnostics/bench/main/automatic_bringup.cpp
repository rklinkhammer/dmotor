#include "gpio_diagnostic.hpp"
#include "heartbeat_pin.hpp"
#include "hb_indicator.hpp"
#include "dmotor_diag/automatic_bringup.hpp"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <atomic>
#include <cstdio>

namespace {
const gpio_num_t inputs[] = {GPIO_NUM_41, GPIO_NUM_40, GPIO_NUM_39, GPIO_NUM_12,
                            GPIO_NUM_13, GPIO_NUM_14, GPIO_NUM_42, GPIO_NUM_47};
struct Sample { uint32_t levels; bool hb; bool permit; };
QueueHandle_t samples;
dmotor_monitor::HeartbeatIndicator indicator;
std::atomic<bool> uart_failed{false};
void control(void*) {
    dmotor_diag::AutomaticBringup controller;
    auto wake = xTaskGetTickCount();
    for (;;) {
        uint32_t levels = 0;
        for (unsigned i = 0; i < sizeof(inputs)/sizeof(inputs[0]); ++i)
            levels |= static_cast<uint32_t>(gpio_get_level(inputs[i])) << i;
        controller.step(static_cast<uint64_t>(esp_timer_get_time()),
                        (levels & 2U) != 0, (levels & 4U) != 0, (levels & 8U) != 0);
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_8, controller.permit()));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_9, 0));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_10, 0));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_11, 0));
        ESP_ERROR_CHECK(gpio_set_level(bench_heartbeat_pin, controller.heartbeat()));
        indicator.observe(controller.heartbeat());
        Sample sample{levels, controller.heartbeat(), controller.permit()};
        xQueueOverwrite(samples, &sample);
        vTaskDelayUntil(&wake, 1);
    }
}
void status(void*) {
    for (;;) {
        Sample s{};
        if (xQueuePeek(samples, &s, 0) == pdTRUE) {
            char text[384];
            const auto bit = [&](unsigned n) { return unsigned((s.levels >> n) & 1U); };
            const int n = snprintf(text, sizeof(text),
                "AUTO BRINGUP HB=50Hz level=%u PERMIT0=%u STOP40=%u HALT39=%u nFAULT12=%u ARM41=%u ALERT47=%u nFAULT13/14/42=%u/%u/%u UART_TX_FAILED=%u; channels1-3 OFF; no sensor policy\r\n",
                unsigned(s.hb), unsigned(s.permit), bit(1), bit(2), bit(3), bit(0), bit(7),
                bit(4), bit(5), bit(6), unsigned(uart_failed.load()));
            if (n > 0 && n < static_cast<int>(sizeof(text)))
                usb_serial_jtag_write_bytes(text, static_cast<size_t>(n), pdMS_TO_TICKS(20));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
}
void start_gpio_diagnostic() {
    static_assert(configTICK_RATE_HZ == 1000, "Automatic bring-up requires 1 kHz tick");
    gpio_config_t cfg{};
    for (auto pin : inputs) if (pin != GPIO_NUM_39) cfg.pin_bit_mask |= 1ULL << pin;
    cfg.mode = GPIO_MODE_INPUT;
    cfg.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));
    cfg.pin_bit_mask = 1ULL << GPIO_NUM_39;
    cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&cfg));
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    samples = xQueueCreate(1, sizeof(Sample));
    ESP_ERROR_CHECK(samples ? ESP_OK : ESP_ERR_NO_MEM);
    (void)indicator.start();
    ESP_ERROR_CHECK(xTaskCreate(control, "auto_io", 3072, nullptr, 5, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(status, "auto_status", 3072, nullptr, 1, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
void fail_gpio_diagnostic() {
    // Diagnostic UART is not admission authority in automatic bring-up.
    uart_failed.store(true);
}
