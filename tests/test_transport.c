#include "../espnow_fluidnc_transport.h"
#include "../espnow_fluidnc_nvs.h"
#include "../espnow_fluidnc_crypto.h"
#include "stubs/nvs.h"
#include "stubs/esp_now.h"
#include "stubs/esp_wifi.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
unsigned stub_add_count, stub_mod_count, stub_del_count;
esp_now_peer_info_t stub_last_peer;
uint8_t stub_last_del[ESP_NOW_ETH_ALEN];
int stub_peer_exists;
uint8_t stub_pmk[ESP_NOW_KEY_LEN];
unsigned stub_pmk_count;
wifi_mode_t stub_wifi_mode = WIFI_MODE_APSTA;
static struct { char key[16]; uint8_t bytes[256]; size_t len; } nvs_items[3];
static unsigned nvs_count;
esp_err_t nvs_open(const char *n,int m,nvs_handle_t*h){(void)n;(void)m;*h=1;return ESP_OK;}
esp_err_t nvs_commit(nvs_handle_t h){(void)h;return ESP_OK;}
esp_err_t nvs_close(nvs_handle_t h){(void)h;return ESP_OK;}
esp_err_t nvs_set_blob(nvs_handle_t h,const char*k,const void*d,size_t n){(void)h;unsigned i;for(i=0;i<nvs_count;i++)if(strcmp(nvs_items[i].key,k)==0)break;if(i==3||n>sizeof(nvs_items[i].bytes))return ESP_FAIL;if(i==nvs_count)nvs_count++;strncpy(nvs_items[i].key,k,sizeof(nvs_items[i].key)-1);if(n)memcpy(nvs_items[i].bytes,d,n);nvs_items[i].len=n;return ESP_OK;}
esp_err_t nvs_get_blob(nvs_handle_t h,const char*k,void*d,size_t*n){(void)h;for(unsigned i=0;i<nvs_count;i++)if(strcmp(nvs_items[i].key,k)==0){if(!d||*n<nvs_items[i].len){*n=nvs_items[i].len;return ESP_ERR_NVS_INVALID_LENGTH;}memcpy(d,nvs_items[i].bytes,nvs_items[i].len);*n=nvs_items[i].len;return ESP_OK;}return ESP_ERR_NVS_NOT_FOUND;}
static bool seed_get(void*x,const char*k,void*d,size_t*n){(void)x;return nvs_get_blob(1,k,d,n)==ESP_OK;}
static bool seed_set(void*x,const char*k,const void*d,size_t n){(void)x;return nvs_set_blob(1,k,d,n)==ESP_OK;}
static bool seed_commit(void*x){(void)x;return true;}
uint8_t stub_wifi_channel = 11;
int main(void)
{
    efn_ctx_t ctx;
    uint8_t mac[6] = { 2, 1, 2, 3, 4, 5 };
    uint8_t key[16];
    memset(&ctx, 0, sizeof(ctx));
    memset(key, 0xA6, sizeof(key));
    ctx.peer_count = 1;
    memcpy(ctx.peers[0].mac, mac, 6);
    memcpy(ctx.peers[0].lmk, key, 16);
    efn_blob_store_t store = { seed_get, seed_set, seed_commit, NULL };
    uint8_t secret[32]; memset(secret, 0x3c, sizeof(secret));
    assert(efn_nvs_save(&store, ctx.peers, 1, secret));
    assert(efn_transport_init(&ctx));
    assert(stub_add_count == 1);
    assert(stub_pmk_count == 1u);
    uint8_t expected_pmk_hash[32];
    assert(efn_sha256((const uint8_t *)"fluiddial-espnow-pmk-v1", 23u, expected_pmk_hash));
    assert(memcmp(stub_pmk, expected_pmk_hash, 16) == 0);
    efn_zero(expected_pmk_hash, sizeof(expected_pmk_hash));
    assert(efn_transport_peer_count() == 1u);
    uint8_t restored_mac[6];
    assert(efn_transport_get_peer(0, restored_mac));
    assert(memcmp(restored_mac, mac, 6) == 0);
    assert(memcmp(stub_last_peer.peer_addr, mac, 6) == 0);
    assert(memcmp(stub_last_peer.lmk, key, 16) == 0);
    assert(stub_last_peer.encrypt == 1);
    assert(stub_last_peer.channel == 0);
    assert(stub_last_peer.ifidx == WIFI_IF_AP);
    assert(efn_transport_channel() == 11);
    assert(efn_transport_ifidx() == WIFI_IF_AP);
    assert(efn_transport_set_peer(mac, key));
    assert(stub_mod_count == 1);
    assert(stub_last_peer.encrypt == 1 && stub_last_peer.ifidx == WIFI_IF_AP);
    stub_wifi_mode = WIFI_MODE_STA;
    stub_wifi_channel = 6;
    assert(efn_transport_channel() == 6);
    assert(efn_transport_ifidx() == WIFI_IF_STA);
    stub_peer_exists = 1;
    efn_transport_sync_wifi();
    assert(stub_mod_count == 2);
    assert(stub_last_peer.ifidx == WIFI_IF_STA);
    assert(efn_unpair(&ctx, 1));
    assert(stub_del_count == 1 && memcmp(stub_last_del, mac, 6) == 0);
    assert(ctx.peer_count == 0);
    assert(efn_transport_peer_count() == 0u);
    puts("ESP-NOW peer restore/add/mod/del and APSTA channel/interface: PASS");
    return 0;
}
