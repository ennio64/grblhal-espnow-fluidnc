#ifndef ESPNOW_FLUIDNC_PROTO_H
#define ESPNOW_FLUIDNC_PROTO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define EFN_MAX_PEERS 8u
#define EFN_RADIO_MAX 250u
#define EFN_PAIR_WINDOW_MS 60000u
#define EFN_FRAGMENT_DATA 238u
#define EFN_MAX_FRAGMENTS 8u
typedef enum {EFN_IDLE,EFN_WAIT_CONFIRM,EFN_WAIT_COMPLETE,EFN_CONNECTED} efn_state_t;
typedef struct {uint8_t mac[6],lmk[16];} efn_peer_t;
typedef struct {uint32_t nonce,highest;uint64_t bitmap;uint32_t underflows;uint32_t last_rotate_ms;} efn_replay_t;
typedef struct {uint8_t data[1904];uint8_t seq,total,mask;uint32_t started_ms;} efn_reassembly_t;
typedef struct {
 bool (*send_packet)(const uint8_t mac[6],const uint8_t *p,size_t n);
 bool (*set_peer)(const uint8_t mac[6],const uint8_t lmk[16]); bool (*del_peer)(const uint8_t mac[6]);
 uint8_t (*get_channel)(void); uint32_t (*now_ms)(void); bool (*random_bytes)(uint8_t*,size_t);
 void (*on_rx_stream_bytes)(const uint8_t*,size_t); bool (*nvs_save)(const efn_peer_t*,size_t); size_t (*nvs_load)(efn_peer_t*,size_t); bool (*nvs_delete)(size_t);
 void (*log_msg)(const char*);
} efn_io_t;
typedef struct {efn_io_t io;efn_state_t state;uint32_t pair_deadline,handshake_deadline,last_keepalive;uint8_t self_mac[6],host_pub[65],host_priv[32],dial_mac[6],dial_pub[65],session[16],discovery[91],challenge[124],lmk[16],hostname[32];efn_peer_t peers[8];size_t peer_count;efn_replay_t replay;efn_reassembly_t rx;uint8_t tx_seq;} efn_ctx_t;
void efn_init(efn_ctx_t*,const efn_io_t*,const uint8_t mac[6],const char *hostname);
bool efn_pair_open(efn_ctx_t*);void efn_cancel(efn_ctx_t*);bool efn_unpair(efn_ctx_t*,size_t index);
void efn_receive(efn_ctx_t*,const uint8_t mac[6],const uint8_t *p,size_t n);void efn_poll(efn_ctx_t*);
bool efn_send_stream(efn_ctx_t*,const uint8_t mac[6],const uint8_t *p,size_t n);
bool efn_replay_accept(efn_replay_t*,uint32_t nonce,uint32_t counter,uint32_t now);
#endif
