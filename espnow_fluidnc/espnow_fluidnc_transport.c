#include "espnow_fluidnc_transport.h"
#include <string.h>
#include "esp_idf_version.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_random.h"
#include "nvs_flash.h"
#include "espnow_fluidnc_nvs.h"
#include "espnow_fluidnc_crypto.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#define QDEPTH 16u
#define QDATA 250u
#define TXDEPTH 16u
typedef struct { uint8_t mac[ESP_NOW_ETH_ALEN], data[QDATA]; uint16_t len; } rx_event_t;
typedef struct { uint8_t mac[ESP_NOW_ETH_ALEN], data[QDATA]; uint16_t len; } tx_event_t;
static StaticQueue_t rx_qcb, tx_qcb;
static uint8_t rx_qmem[QDEPTH * sizeof(rx_event_t)];
static uint8_t tx_qmem[TXDEPTH * sizeof(tx_event_t)];
static QueueHandle_t rx_q, tx_q;
static StaticTask_t task_tcb;
static StackType_t task_stack[4096];
static efn_ctx_t *g_ctx;
static wifi_interface_t active_if = WIFI_IF_STA;
static uint8_t active_channel;
static wifi_interface_t registered_if = WIFI_IF_STA;
static nvs_handle_t efn_nvs_handle;
static uint8_t nvs_secret[32];
static efn_peer_t radio_peers[EFN_MAX_PEERS];
static size_t radio_peer_count;
static portMUX_TYPE peer_mux = portMUX_INITIALIZER_UNLOCKED;
static efn_blob_store_t blob_store;

static bool wifi_snapshot(void)
{
    wifi_mode_t mode;
    uint8_t primary = 0;
    wifi_second_chan_t secondary = WIFI_SECOND_CHAN_NONE;
    if (esp_wifi_get_mode(&mode) != ESP_OK)
        return false;
    /* FluidNC espnowInterface(): AP is selected for AP and APSTA. */
    if (mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA)
        active_if = WIFI_IF_AP;
    else if (mode == WIFI_MODE_STA)
        active_if = WIFI_IF_STA;
    else
        return false;
    if (active_if == WIFI_IF_AP) {
        wifi_config_t config;
        memset(&config, 0, sizeof(config));
        if (esp_wifi_get_config(WIFI_IF_AP, &config) == ESP_OK &&
            config.ap.channel >= 1 && config.ap.channel <= 14) {
            active_channel = config.ap.channel;
            return true;
        }
    }
    if (esp_wifi_get_channel(&primary, &secondary) != ESP_OK || primary < 1 || primary > 14)
        return false;
    active_channel = primary;
    return true;
}

uint8_t efn_transport_channel(void)
{
    (void)wifi_snapshot();
    return active_channel;
}

uint8_t efn_transport_ifidx(void)
{
    (void)wifi_snapshot();
    return (uint8_t)active_if;
}

bool efn_transport_set_peer(const uint8_t mac[6], const uint8_t lmk[16])
{
    esp_now_peer_info_t peer;
    esp_err_t err;
    if (!mac || !lmk || !wifi_snapshot())
        return false;
    memset(&peer, 0, sizeof(peer));
    memcpy(peer.peer_addr, mac, ESP_NOW_ETH_ALEN);
    memcpy(peer.lmk, lmk, ESP_NOW_KEY_LEN);
    peer.encrypt = true;
    /* FluidNC uses channel 0: follow the Wi-Fi interface's current channel. */
    peer.channel = 0;
    peer.ifidx = active_if;
    if (esp_now_is_peer_exist(mac))
        err = esp_now_mod_peer(&peer);
    else
        err = esp_now_add_peer(&peer);
    if (err != ESP_OK)
        return false;
    portENTER_CRITICAL(&peer_mux);
    size_t i;
    for (i = 0; i < radio_peer_count; i++)
        if (memcmp(radio_peers[i].mac, mac, ESP_NOW_ETH_ALEN) == 0)
            break;
    if (i == radio_peer_count && radio_peer_count < EFN_MAX_PEERS)
        radio_peer_count++;
    if (i < radio_peer_count) {
        memcpy(radio_peers[i].mac, mac, ESP_NOW_ETH_ALEN);
        memcpy(radio_peers[i].lmk, lmk, ESP_NOW_KEY_LEN);
    }
    portEXIT_CRITICAL(&peer_mux);
    return true;
}

bool efn_transport_del_peer(const uint8_t mac[6])
{
    if (!mac)
        return false;
    if (esp_now_is_peer_exist(mac) && esp_now_del_peer(mac) != ESP_OK)
        return false;
    portENTER_CRITICAL(&peer_mux);
    for (size_t i = 0; i < radio_peer_count; i++) {
        if (memcmp(radio_peers[i].mac, mac, ESP_NOW_ETH_ALEN) == 0) {
            if (i + 1u < radio_peer_count)
                memmove(&radio_peers[i], &radio_peers[i + 1u], (radio_peer_count - i - 1u) * sizeof(radio_peers[0]));
            radio_peer_count--;
            memset(&radio_peers[radio_peer_count], 0, sizeof(radio_peers[0]));
            break;
        }
    }
    portEXIT_CRITICAL(&peer_mux);
    return true;
}

void efn_transport_sync_wifi(void)
{
    if (!wifi_snapshot())
        return;
    if (active_if != registered_if) {
        for (size_t i = 0; g_ctx && i < g_ctx->peer_count; i++)
            (void)efn_transport_set_peer(g_ctx->peers[i].mac, g_ctx->peers[i].lmk);
        registered_if = active_if;
    }
    /* Peer channel zero is the FluidNC policy: follow the AP/STA channel.
     * Refresh the snapshot on channel changes; no esp_wifi_set_channel call
     * is made because that would disrupt the driver's active Wi-Fi link. */
}

size_t efn_transport_peer_count(void)
{
    size_t count;
    portENTER_CRITICAL(&peer_mux);
    count = radio_peer_count;
    portEXIT_CRITICAL(&peer_mux);
    return count;
}

bool efn_transport_get_peer(size_t index, uint8_t mac[6])
{
    bool ok = false;
    if (!mac)
        return false;
    portENTER_CRITICAL(&peer_mux);
    if (index < radio_peer_count) {
        memcpy(mac, radio_peers[index].mac, ESP_NOW_ETH_ALEN);
        ok = true;
    }
    portEXIT_CRITICAL(&peer_mux);
    return ok;
}

static bool nvs_get(void *ctx, const char *key, void *data, size_t *len)
{
    return nvs_get_blob(*(nvs_handle_t *)ctx, key, data, len) == ESP_OK;
}
static bool nvs_set(void *ctx, const char *key, const void *data, size_t len)
{
    return nvs_set_blob(*(nvs_handle_t *)ctx, key, data, len) == ESP_OK;
}
static bool nvs_commit_cb(void *ctx)
{
    return nvs_commit(*(nvs_handle_t *)ctx) == ESP_OK;
}
static size_t nvs_load_peers(efn_peer_t *peers, size_t max)
{
    return efn_nvs_load(&blob_store, peers, max, nvs_secret);
}
static bool nvs_save_peers(const efn_peer_t *peers, size_t count)
{
    return efn_nvs_save(&blob_store, peers, count, nvs_secret);
}
static uint32_t now_ms(void)
{
    return (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
}
static bool random_bytes(uint8_t *data, size_t len)
{
    if (!data || len == 0)
        return false;
    esp_fill_random(data, len);
    return true;
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void rx_cb(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    const uint8_t *mac = recv_info ? recv_info->src_addr : NULL;
#else
static void rx_cb(const uint8_t *mac, const uint8_t *data, int len)
{
#endif
    rx_event_t event;
    if (!rx_q || !mac || !data || len <= 0 || len > (int)QDATA)
        return;
    memcpy(event.mac, mac, ESP_NOW_ETH_ALEN);
    memcpy(event.data, data, (size_t)len);
    event.len = (uint16_t)len;
    (void)xQueueSend(rx_q, &event, 0);
}

static void tx_cb(const uint8_t *mac, esp_now_send_status_t status)
{
    (void)mac;
    (void)status;
}

static bool radio_send(const uint8_t mac[6], const uint8_t *data, size_t len)
{
    if (!mac || !data || len == 0 || len > QDATA)
        return false;
    (void)wifi_snapshot();
    return esp_now_send(mac, data, len) == ESP_OK;
}

static bool send_packet(const uint8_t mac[6], const uint8_t *data, size_t len)
{
    return efn_transport_queue_tx(mac, data, len);
}

bool efn_transport_queue_tx(const uint8_t mac[6], const uint8_t *data, size_t len)
{
    tx_event_t event;
    if (!tx_q || !mac || !data || len == 0 || len > QDATA)
        return false;
    memcpy(event.mac, mac, ESP_NOW_ETH_ALEN);
    memcpy(event.data, data, len);
    event.len = (uint16_t)len;
    return xQueueSend(tx_q, &event, 0) == pdTRUE;
}

static void worker(void *arg)
{
    rx_event_t rx;
    tx_event_t tx;
    uint8_t previous_channel = 0;
    (void)arg;
    for (;;) {
        efn_transport_sync_wifi();
        if (active_channel != previous_channel) {
            previous_channel = active_channel;
            /* peer.channel=0 is deliberately retained; ESP-NOW follows Wi-Fi. */
        }
        if (xQueueReceive(rx_q, &rx, pdMS_TO_TICKS(10)) == pdTRUE)
            efn_receive(g_ctx, rx.mac, rx.data, rx.len);
        if (xQueueReceive(tx_q, &tx, 0) == pdTRUE)
            (void)radio_send(tx.mac, tx.data, tx.len);
        efn_poll(g_ctx);
    }
}

bool efn_transport_init(efn_ctx_t *ctx)
{
    TaskHandle_t task;
    if (!ctx || !wifi_snapshot())
        return false;
    g_ctx = ctx;
    if (nvs_open("espnow", NVS_READWRITE, &efn_nvs_handle) != ESP_OK)
        return false;
    blob_store.get = nvs_get;
    blob_store.set = nvs_set;
    blob_store.commit = nvs_commit_cb;
    blob_store.ctx = &efn_nvs_handle;
    g_ctx->peer_count = nvs_load_peers(g_ctx->peers, EFN_MAX_PEERS);
    /* efn_nvs_load zeroizes its output secret on authentication failure. Read
     * the persisted secret again so a damaged pairs blob cannot replace it. */
    size_t secret_len = sizeof(nvs_secret);
    esp_err_t secret_status = nvs_get_blob(efn_nvs_handle, "secret", nvs_secret, &secret_len);
    /* Create the v3 secret only for a genuinely new namespace. Never replace
     * an existing but unauthenticated/corrupt store. */
    if (secret_status == ESP_ERR_NVS_NOT_FOUND) {
        efn_peer_t empty_roster[1];
        memset(empty_roster, 0, sizeof(empty_roster));
        if (!random_bytes(nvs_secret, sizeof(nvs_secret)) ||
            !efn_nvs_save(&blob_store, empty_roster, 0, nvs_secret))
            return false;
    } else if (secret_status != ESP_OK || secret_len != sizeof(nvs_secret)) {
        return false;
    }
    g_ctx->io.nvs_load = nvs_load_peers;
    g_ctx->io.nvs_save = nvs_save_peers;
    g_ctx->io.now_ms = now_ms;
    g_ctx->io.random_bytes = random_bytes;
    uint8_t local_mac[ESP_NOW_ETH_ALEN];
    if (esp_wifi_get_mac(active_if, local_mac) == ESP_OK)
        memcpy(g_ctx->self_mac, local_mac, sizeof(local_mac));
    g_ctx->io.send_packet = send_packet;
    g_ctx->io.set_peer = efn_transport_set_peer;
    g_ctx->io.del_peer = efn_transport_del_peer;
    g_ctx->io.get_channel = efn_transport_channel;
    registered_if = active_if;
    rx_q = xQueueCreateStatic(QDEPTH, sizeof(rx_event_t), rx_qmem, &rx_qcb);
    tx_q = xQueueCreateStatic(TXDEPTH, sizeof(tx_event_t), tx_qmem, &tx_qcb);
    if (!rx_q || !tx_q)
        return false;
    if (esp_now_init() != ESP_OK)
        return false;
    {
        static const uint8_t pmk_label[] = "fluiddial-espnow-pmk-v1";
        uint8_t digest[32];
        bool derived = efn_sha256(pmk_label, sizeof(pmk_label) - 1u, digest);
        esp_err_t pmk_status = derived ? esp_now_set_pmk(digest) : ESP_FAIL;
        efn_zero(digest, sizeof(digest));
        if (pmk_status != ESP_OK)
            return false;
    }
    if (esp_now_register_recv_cb(rx_cb) != ESP_OK)
        return false;
    if (esp_now_register_send_cb(tx_cb) != ESP_OK)
        return false;
    /* efn_init() loads and decrypts the NVS roster; restore each encrypted peer. */
    for (size_t i = 0; i < g_ctx->peer_count; i++) {
        if (!efn_transport_set_peer(g_ctx->peers[i].mac, g_ctx->peers[i].lmk))
            return false;
    }
    task = xTaskCreateStatic(worker, "efn", 4096, NULL,
                             tskIDLE_PRIORITY + 2, task_stack, &task_tcb);
    return task != NULL;
}

void efn_transport_start_pair_scan(void)
{
    /* FluidNC keeps ESP-NOW on the active Wi-Fi channel; the pendant scans. */
    (void)wifi_snapshot();
}
