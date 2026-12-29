#include "input_manager.h"

#include <stdbool.h>
#include "esp_check.h"
// #include "iot_button.h"
#include "driver/pulse_cnt.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "freertos/FreeRTOS.h"

// tag for logging
static const char *TAG = "INPUT_MANAGER";

ESP_EVENT_DEFINE_BASE(INPUT_EVENT);

// ************ Global Data ****************

static bool s_initialized = false;

static pcnt_unit_handle_t       s_pcnt = NULL;
static pcnt_channel_handle_t    s_pcnt_chan_a = NULL;
static pcnt_channel_handle_t    s_pcnt_chan_b = NULL;

// static button_handle_t  s_button = NULL;

// ************ End Global Data ****************

static bool IRAM_ATTR pcnt_on_reach_cb(pcnt_unit_handle_t unit,
                                       const pcnt_watch_event_data_t *data,
                                       void *user_ctx)
{
    (void)user_ctx;
    (void)unit;

    BaseType_t high_task_wakeup = pdFALSE;
    input_event_id_t evt = (data->watch_point_value > 0)
        ? INPUT_EVENT_ENC_CW
        : INPUT_EVENT_ENC_CCW;
    
    esp_event_isr_post(INPUT_EVENT, evt, NULL, 0, &high_task_wakeup);
    return high_task_wakeup;
}

// ********************************************************************
// ********************* PRIVATE HELPER FUNCTIONS *********************
// ********************************************************************



// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

esp_err_t input_manager_init(void)
{
    if (s_initialized)
    {
        return ESP_OK;
    }

    // ================= config and install pulse-counter =================
    esp_err_t ret = ESP_OK;
    pcnt_unit_config_t pcnt_cfg =
    {
        .high_limit = CONFIG_INPUT_COUNTS_PER_DETENT,
        .low_limit  = -CONFIG_INPUT_COUNTS_PER_DETENT,
    };
    ESP_GOTO_ON_ERROR(pcnt_new_unit(&pcnt_cfg, &s_pcnt), err,
        TAG, "Failed to create pulse-counter unit handle.");

    // ================= config and set glitch filter =================
    pcnt_glitch_filter_config_t glitch_cfg =
    {
        .max_glitch_ns = 1000,
    };
    ESP_GOTO_ON_ERROR(pcnt_unit_set_glitch_filter(s_pcnt, &glitch_cfg), err,
        TAG, "Failed to set glitch filter.");

    // ================= create channels =================
    pcnt_chan_config_t chan_a_cfg =
    {
        .edge_gpio_num  = CONFIG_INPUT_ENC_A_GPIO,
        .level_gpio_num = CONFIG_INPUT_ENC_B_GPIO,
    };
    pcnt_chan_config_t chan_b_cfg =
    {
        .edge_gpio_num  = CONFIG_INPUT_ENC_B_GPIO,
        .level_gpio_num = CONFIG_INPUT_ENC_A_GPIO,
    };

    ESP_GOTO_ON_ERROR(pcnt_new_channel(s_pcnt, &chan_a_cfg, &s_pcnt_chan_a), err,
        TAG, "Failed to create channel A.");
    ESP_GOTO_ON_ERROR(pcnt_new_channel(s_pcnt, &chan_b_cfg, &s_pcnt_chan_b), err,
        TAG, "Failed to create channel B.");

    // ================= configure pull-ups =================
#ifdef CONFIG_INPUT_ENABLE_INTERNAL_PULLUPS
    ESP_GOTO_ON_ERROR(gpio_set_pull_mode(CONFIG_INPUT_ENC_A_GPIO, GPIO_PULLUP_ONLY),
        err, TAG, "Failed to enable channel A pull-up.");
    ESP_GOTO_ON_ERROR(gpio_set_pull_mode(CONFIG_INPUT_ENC_B_GPIO, GPIO_PULLUP_ONLY),
        err, TAG, "Failed to enable channel B pull-up.");
#endif

    // ================= set channel actions =================
    ESP_GOTO_ON_ERROR(pcnt_channel_set_edge_action(s_pcnt_chan_a,
        PCNT_CHANNEL_EDGE_ACTION_DECREASE, PCNT_CHANNEL_EDGE_ACTION_INCREASE),
        err, TAG, "Failed to set channel A edge action.");
    ESP_GOTO_ON_ERROR(pcnt_channel_set_level_action(s_pcnt_chan_a,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE),
        err, TAG, "Failed to set channel A level action.");

    ESP_GOTO_ON_ERROR(pcnt_channel_set_edge_action(s_pcnt_chan_b,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_DECREASE),
        err, TAG, "Failed to set channel B edge action.");
    ESP_GOTO_ON_ERROR(pcnt_channel_set_level_action(s_pcnt_chan_b,
        PCNT_CHANNEL_LEVEL_ACTION_KEEP, PCNT_CHANNEL_LEVEL_ACTION_INVERSE),
        err, TAG, "Failed to set channel B level action.");

    // ================= add watchpoints and register callbacks =================
    ESP_GOTO_ON_ERROR(pcnt_unit_add_watch_point(s_pcnt, CONFIG_INPUT_COUNTS_PER_DETENT),
        err, TAG, "Failed to add increase watchpoint.");
    ESP_GOTO_ON_ERROR(pcnt_unit_add_watch_point(s_pcnt, -CONFIG_INPUT_COUNTS_PER_DETENT),
        err, TAG, "Failed to add decrease watchpoint.");

    pcnt_event_callbacks_t cbs = 
    {
        .on_reach = pcnt_on_reach_cb, 
    };

    ESP_GOTO_ON_ERROR(pcnt_unit_register_event_callbacks(s_pcnt, &cbs, NULL),
        err, TAG, "Failed to register callback.");

    // ================= enable, clear, & start =================
    ESP_GOTO_ON_ERROR(pcnt_unit_enable(s_pcnt), err,
        TAG, "Failed to enable pulse-counter");
    ESP_GOTO_ON_ERROR(pcnt_unit_clear_count(s_pcnt), err,
        TAG, "Failed to clear pulse-counter");
    ESP_GOTO_ON_ERROR(pcnt_unit_start(s_pcnt), err,
        TAG, "Failed to start pulse-counter");

    ESP_LOGI(TAG, "Successfully initialized input manager.");

    s_initialized = true;
    return ESP_OK;

    err:
        if (s_pcnt)
        {
            pcnt_unit_stop(s_pcnt);
            pcnt_unit_disable(s_pcnt);
        }

        if (s_pcnt_chan_a)
        {
            pcnt_del_channel(s_pcnt_chan_a);
            s_pcnt_chan_a = NULL;
        }
        if (s_pcnt_chan_b)
        {
            pcnt_del_channel(s_pcnt_chan_b);
            s_pcnt_chan_b = NULL;
        }

        if (s_pcnt)
        {
            pcnt_del_unit(s_pcnt);
            s_pcnt = NULL;
        }

        s_initialized = false;
        return ret;
}

esp_err_t input_manager_deinit(void)
{
    if (!s_initialized)
    {
        return ESP_OK;
    }

    esp_err_t ret = ESP_OK;
    esp_err_t err;

    if (s_pcnt)
    {
        err = pcnt_unit_stop(s_pcnt);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to stop pulse-counter unit (%s).", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }

        err = pcnt_unit_disable(s_pcnt);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to disable pulse-counter unit (%s).", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
    }

    if (s_pcnt_chan_a)
    {
        err = pcnt_del_channel(s_pcnt_chan_a);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to delete channel A (%s).", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
        s_pcnt_chan_a = NULL;
    }

    if (s_pcnt_chan_b)
    {
        err = pcnt_del_channel(s_pcnt_chan_b);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to delete channel B (%s).", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
        s_pcnt_chan_b = NULL;
    }

    if (s_pcnt)
    {
        err = pcnt_del_unit(s_pcnt);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to delete pulse-counter unit (%s).", esp_err_to_name(err));
            if (ret == ESP_OK) ret = err;
        }
        s_pcnt = NULL;
    }

    s_initialized = false;
    return ret;
}