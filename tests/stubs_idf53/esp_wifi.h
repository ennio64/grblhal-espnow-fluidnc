#ifndef ESP_WIFI_H
#define ESP_WIFI_H
#include <stdint.h>
#include <string.h>
#include "esp_err.h"
typedef enum { WIFI_MODE_NULL=0, WIFI_MODE_STA=1, WIFI_MODE_AP=2, WIFI_MODE_APSTA=3 } wifi_mode_t;
typedef enum { WIFI_IF_STA=0, WIFI_IF_AP=1 } wifi_interface_t;
typedef enum { WIFI_SECOND_CHAN_NONE=0 } wifi_second_chan_t;
typedef struct { struct { uint8_t channel; } ap; } wifi_config_t;
extern wifi_mode_t stub_wifi_mode;
extern uint8_t stub_wifi_channel;
static inline esp_err_t esp_wifi_get_mode(wifi_mode_t *m) { *m=stub_wifi_mode; return ESP_OK; }
static inline esp_err_t esp_wifi_get_channel(uint8_t *c, wifi_second_chan_t *s) { *c=stub_wifi_channel; if(s)*s=WIFI_SECOND_CHAN_NONE; return ESP_OK; }
static inline esp_err_t esp_wifi_get_config(wifi_interface_t i,wifi_config_t*c){(void)i;c->ap.channel=stub_wifi_channel;return ESP_OK;}
static inline esp_err_t esp_wifi_get_mac(wifi_interface_t i,uint8_t*m){(void)i;memset(m,0x22,6);return ESP_OK;}
#endif
