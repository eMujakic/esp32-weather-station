#include "wifi_manager.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_check.h"
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

// tag for logging
static const char *TAG = "WIFI_MANAGER";

// compiler warning if not including secrets.h
#if __has_include("secrets.h")
    #include "secrets.h"
#else
    #warning "secrets.h not found! Copy secrets.h.example to secrets.h and add WiFi credentials."
    #define SECRETS_WIFI_SSID   ""
    #define SECRETS_WIFI_PW     ""
#endif

// event group bits
#define WIFI_CONNECTED_BIT  BIT0

// ************ Global Data ****************

static bool s_initialized = false;

static EventGroupHandle_t s_wifi_event_group;

static esp_netif_t *s_wifi_sta_netif = NULL;

static esp_event_handler_instance_t s_wifi_handler = NULL;
static esp_event_handler_instance_t s_ip_handler = NULL;

// ************ End Global Data ****************

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************

static void event_handler(void *arg,
                          esp_event_base_t event_base,
                          int32_t eid,
                          void *e_data)
{
    if (event_base == WIFI_EVENT)
    {
        switch(eid)
        {
            case WIFI_EVENT_STA_START:
                esp_wifi_connect(); // todo
                break;
            
            case WIFI_EVENT_STA_DISCONNECTED:
                break; // todo
        }
    }
    else if (event_base == IP_EVENT)
    {
        switch (eid)
        {
            case IP_EVENT_STA_GOT_IP:
                break;
            
            case IP_EVENT_STA_LOST_IP:
                break;
        }
    }
}

static esp_err_t config_wifi_led(void)
{
#if CONFIG_WIFI_STATUS_LED >= 0
    gpio_config_t cfg =
    {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << CONFIG_WIFI_STATUS_LED
    };
    return gpio_config(&cfg);
#else
    return ESP_OK;
#endif
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t wifi_manager_init(void)
{
    esp_err_t ret;

    // block multi-initializations
    if (s_initialized)
    {
        return ESP_OK;
    }

    // ================= configure status led and drive high =================
    ret = config_wifi_led();
#if CONFIG_WIFI_STATUS_LED >= 0
    if (ret != ESP_OK)
    {
        ESP_LOGW(TAG, "Failed to configure WiFi status LED.");
    }
    else
    {
        gpio_set_level(CONFIG_WIFI_STATUS_LED, 1);
    }
#endif

    // ================= create event group =================
    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL)
    {
        ESP_LOGE(TAG, "Insufficient memory for event group!");
        return ESP_ERR_NO_MEM;
    }

    // create default wifi station network interface
    s_wifi_sta_netif = esp_netif_create_default_wifi_sta();
    if (s_wifi_sta_netif == NULL)
    {
        ESP_LOGE(TAG, "Failed to create default Wifi Station netif.");
        vEventGroupDelete(s_wifi_event_group);
        s_wifi_event_group = NULL;
        return ESP_ERR_NO_MEM;
    }

    // ================= initialize WiFi driver =================
    wifi_init_config_t wifi_init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ret = esp_wifi_init(&wifi_init_cfg);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize WiFi driver.");
        vEventGroupDelete(s_wifi_event_group);
        s_wifi_event_group = NULL;
        esp_netif_destroy_default_wifi(s_wifi_sta_netif);
        s_wifi_sta_netif = NULL;
        return ret;
    }

    // ================= register event handlers =================
    ESP_GOTO_ON_ERROR(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
        &event_handler, NULL, &s_wifi_handler),
        err, TAG, "Failed to register WiFi event handler.");

    ESP_GOTO_ON_ERROR(esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID,
        &event_handler, NULL, &s_ip_handler),
        err, TAG, "Failed to register IP event handler.");

    // ================= configure WiFi =================
    wifi_config_t wifi_cfg = 
    {
        .sta.ssid       = SECRETS_WIFI_SSID,
        .sta.password   = SECRETS_WIFI_PW,
        .sta.threshold.authmode = WIFI_AUTH_WPA2_PSK,
        .sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
    };
    ESP_GOTO_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA),
        err, TAG, "Failed to set WiFi mode.");
    ESP_GOTO_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg),
        err, TAG, "Failed to set WiFi config.");

    //  ================= start WiFi =================
    ESP_GOTO_ON_ERROR(esp_wifi_start(), err,
        TAG, "Failed to start WiFi.");

    // ================= return success =================
    ESP_LOGI(TAG, "Successfully initialized wifi_manager.");
    s_initialized = true;
    return ESP_OK;

    err:
        if (s_wifi_handler)
        {
            esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
            s_wifi_handler);
            s_wifi_handler = NULL;
        }
            
        if (s_ip_handler)
        {
            esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID,
            s_ip_handler);
            s_ip_handler = NULL;
        }

        esp_wifi_deinit();

        esp_netif_destroy_default_wifi(s_wifi_sta_netif);
        s_wifi_sta_netif = NULL;
        
        if (s_wifi_event_group)
        {
            vEventGroupDelete(s_wifi_event_group);
            s_wifi_event_group = NULL;
        }

        return ret;
}

esp_err_t wifi_manager_deinit(void)
{
    if (!s_initialized)
    {
        ESP_LOGW(TAG, "wifi_manager not initialized in deinit.");
        return ESP_OK;
    }

    esp_err_t ret = ESP_OK;
    esp_err_t err;

    // ============= unregistering handlers =============
    if (s_wifi_handler)
        {
            err = esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
            s_wifi_handler);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Failed to unregister WiFi event handler: %s", esp_err_to_name(err));
                if (ret == ESP_OK) ret = err;
            }
            s_wifi_handler = NULL;
        }
            
    if (s_ip_handler)
        {
            err = esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID,
            s_ip_handler);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Failed to unregister IP event handler: %s", esp_err_to_name(err));
                if (ret == ESP_OK) ret = err;
            }
            s_ip_handler = NULL;
        }
    
    // ============= stop WiFi =============
    err = esp_wifi_stop();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to stop WiFi: %s", esp_err_to_name(err));
        if (ret == ESP_OK) ret = err;
    }

    // ============= deinit wifi =============
    err = esp_wifi_deinit();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to deinit WiFi driver: %s", esp_err_to_name(err));
        if (ret == ESP_OK) ret = err;
    }

    // ============= destroy wifi network interface =============
    if (s_wifi_sta_netif)
    {
        esp_netif_destroy_default_wifi(s_wifi_sta_netif);
        s_wifi_sta_netif = NULL;
    }

    // ============= delete event group =============
    if (s_wifi_event_group)
        {
            vEventGroupDelete(s_wifi_event_group);
            s_wifi_event_group = NULL;
        }

    // disable status LED
#if CONFIG_WIFI_STATUS_LED >= 0
    gpio_set_level(CONFIG_WIFI_STATUS_LED, 0);
#endif

    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Successfully deinitialized wifi_manager.");
    }
    s_initialized = false;
    return ret;
}