#ifndef ESP_NOW_H
#define ESP_NOW_H
#include <stdint.h>
#include "esp_err.h"
#include "esp_idf_version.h"
#define ESP_NOW_KEY_LEN 16
#define ESP_NOW_ETH_ALEN 6
typedef enum { ESP_NOW_SEND_SUCCESS = 0, ESP_NOW_SEND_FAIL } esp_now_send_status_t;
typedef struct { const uint8_t *src_addr; const uint8_t *des_addr; } esp_now_recv_info_t;
typedef struct { uint8_t peer_addr[ESP_NOW_ETH_ALEN]; uint8_t lmk[ESP_NOW_KEY_LEN]; uint8_t channel; uint8_t ifidx; int encrypt; } esp_now_peer_info_t;
extern unsigned stub_add_count, stub_mod_count, stub_del_count;
extern esp_now_peer_info_t stub_last_peer;
extern uint8_t stub_last_del[ESP_NOW_ETH_ALEN];
extern int stub_peer_exists;
extern uint8_t stub_pmk[ESP_NOW_KEY_LEN];
extern unsigned stub_pmk_count;
static inline esp_err_t esp_now_init(void) { return ESP_OK; }
static inline esp_err_t esp_now_set_pmk(const uint8_t *p) { for (int i=0;i<ESP_NOW_KEY_LEN;i++) stub_pmk[i]=p[i]; stub_pmk_count++; return ESP_OK; }
static inline esp_err_t esp_now_send(const uint8_t *m, const uint8_t *d, int n) { (void)m; (void)d; (void)n; return ESP_OK; }
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static inline esp_err_t esp_now_register_recv_cb(void (*cb)(const esp_now_recv_info_t *, const uint8_t *, int)) { (void)cb; return ESP_OK; }
#else
static inline esp_err_t esp_now_register_recv_cb(void (*cb)(const uint8_t *, const uint8_t *, int)) { (void)cb; return ESP_OK; }
#endif
static inline esp_err_t esp_now_register_send_cb(void (*cb)(const uint8_t *, esp_now_send_status_t)) { (void)cb; return ESP_OK; }
static inline int esp_now_is_peer_exist(const uint8_t *mac) { (void)mac; return stub_peer_exists; }
static inline esp_err_t esp_now_add_peer(const esp_now_peer_info_t *p) { stub_add_count++; stub_last_peer = *p; stub_peer_exists = 1; return ESP_OK; }
static inline esp_err_t esp_now_mod_peer(const esp_now_peer_info_t *p) { stub_mod_count++; stub_last_peer = *p; return ESP_OK; }
static inline esp_err_t esp_now_del_peer(const uint8_t *mac) { stub_del_count++; for (int i=0;i<ESP_NOW_ETH_ALEN;i++) stub_last_del[i]=mac[i]; stub_peer_exists=0; return ESP_OK; }
#endif
