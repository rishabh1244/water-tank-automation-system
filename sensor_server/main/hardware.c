#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_timer.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_http_client.h"
#include "esp_netif.h"

#define WIFI_SSID "JioFiber-Pi4T9"
#define WIFI_PASS "12345@54321"

#define SERVER_URL "http://192.168.29.53:3000/api/sensor"

// 18.5 * 11.15 * 11.5
#define TRIG_PIN GPIO_NUM_19  
#define ECHO_PIN GPIO_NUM_21

#define MAX_DISTANCE 400.0
#define MIN_DISTANCE 1.0

#define TANK_LENGTH 18.5
#define TANK_WIDTH  11.15
#define TANK_HEIGHT 11.5   


static const char *TAG = "SYSTEM";


// ---------- WIFI ----------
void wifi_init() {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
    esp_wifi_connect();
}


// ---------- ULTRASONIC ----------
void ultrasonic_init() {
    gpio_set_direction(TRIG_PIN, GPIO_MODE_OUTPUT);
    gpio_set_direction(ECHO_PIN, GPIO_MODE_INPUT);
}

float get_distance_cm() {
    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);

    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_PIN, 0);

    int64_t start_time = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) == 0) {
        if (esp_timer_get_time() - start_time > 30000) return -1;
    }

    int64_t echo_start = esp_timer_get_time();

    while (gpio_get_level(ECHO_PIN) == 1) {
        if (esp_timer_get_time() - echo_start > 30000) return -1;
    }

    int64_t echo_end = esp_timer_get_time();

    float duration = echo_end - echo_start;
    float distance = duration * 0.0343 / 2.0;

    return distance;
}


// ---------- FILTER ----------
float get_filtered_distance() {
    float sum = 0;
    int count = 0;

    for (int i = 0; i < 5; i++) {
        float d = get_distance_cm();

        if (d > MIN_DISTANCE && d < MAX_DISTANCE) {
            sum += d;
            count++;
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }

    if (count == 0) return -1;

    return sum / count;
}
// Tank dimensions (in cm)
float get_level_percent(float distance) {
    if (distance < 0) return -1;  // invalid reading

    // Water level = total height - empty space (distance)
    float level = TANK_HEIGHT - distance;

    // Clamp values (safety)
    if (level < 0) level = 0;
    if (level > TANK_HEIGHT) level = TANK_HEIGHT;

    // Convert to percentage
    float percent = (level / TANK_HEIGHT) * 100.0;

    return percent;
}




// ---------- HTTP ----------
void send_data(float percent , float dist) {
    char post_data[128];

    snprintf(post_data, sizeof(post_data),
             "{\"tankName\":\"Tank-2\",\"sensorOutput\":%.2f,\"distance\":%.2f}",
             percent, dist);


    esp_http_client_config_t config = {
        .url = SERVER_URL,
        .method = HTTP_METHOD_POST,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, post_data, strlen(post_data));

    esp_err_t err = esp_http_client_perform(client);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Sent! Status = %d",
                 esp_http_client_get_status_code(client));
    } else {
        ESP_LOGE(TAG, "HTTP POST failed");
    }

    esp_http_client_cleanup(client);
}


// ---------- MAIN ----------
void app_main() {
    nvs_flash_init();
    wifi_init();
    ultrasonic_init();

    vTaskDelay(pdMS_TO_TICKS(3000)); // wait for WiFi

    while (1) {
        float dist = get_filtered_distance();

        if (dist < 0) {
            printf("No valid reading\n");
        } else {
            float percent = get_level_percent(dist);

            printf("Distance: %.2f cm | Level: %.2f%%\n", dist, percent);

            send_data(percent, dist);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
