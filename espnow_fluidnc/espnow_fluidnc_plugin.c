#include "espnow_fluidnc_plugin.h"
#include <stdlib.h>
#include <string.h>
#if defined(ESP_PLATFORM)
#include "espnow_fluidnc_transport.h"
#include "grbl/hal.h"
#include "grbl/stream.h"
#include "freertos/FreeRTOS.h"
#endif

static efn_ctx_t plugin_ctx;
static bool initialized;

#if defined(ESP_PLATFORM)
#define RX_RING_SIZE 1024u
static io_stream_t primary_stream;
static uint8_t rx_ring[RX_RING_SIZE];
static volatile uint16_t rx_head, rx_tail;
static portMUX_TYPE rx_mux = portMUX_INITIALIZER_UNLOCKED;
static bool stream_wrapped;

static bool ring_put(uint8_t c)
{
    bool stored = false;
    portENTER_CRITICAL(&rx_mux);
    uint16_t next = (uint16_t)((rx_head + 1u) % RX_RING_SIZE);
    if (next != rx_tail) {
        rx_ring[rx_head] = c;
        rx_head = next;
        stored = true;
    }
    portEXIT_CRITICAL(&rx_mux);
    return stored;
}

static int32_t bridge_read(void)
{
    int32_t value = SERIAL_NO_DATA;
    portENTER_CRITICAL(&rx_mux);
    if (rx_tail != rx_head) {
        value = rx_ring[rx_tail];
        rx_tail = (uint16_t)((rx_tail + 1u) % RX_RING_SIZE);
    }
    portEXIT_CRITICAL(&rx_mux);
    return value != SERIAL_NO_DATA ? value :
           (primary_stream.read ? primary_stream.read() : SERIAL_NO_DATA);
}

static void bridge_rx_bytes(const uint8_t *data, size_t len)
{
    if (!data)
        return;
    for (size_t i = 0; i < len; i++) {
        uint8_t c = data[i];
        /* The stream API's registered realtime handler recognizes controls and
         * queues them separately; only non-realtime bytes enter the G-code ring. */
        if (stream_enqueue_realtime_command(c))
            continue;
        (void)ring_put(c); /* overflow is a deliberate non-blocking drop */
    }
}

static void bridge_tee(const char *s, size_t len)
{
    if (!s || !len)
        return;
    size_t peers = efn_transport_peer_count();
    for (size_t i = 0; i < peers; i++) {
        uint8_t mac[6];
        if (!efn_transport_get_peer(i, mac))
            continue;
        size_t offset = 0;
        while (offset < len) {
            size_t chunk = len - offset;
            if (chunk > EFN_FRAGMENT_DATA * EFN_MAX_FRAGMENTS)
                chunk = EFN_FRAGMENT_DATA * EFN_MAX_FRAGMENTS;
            if (!efn_send_stream(&plugin_ctx, mac,
                                 (const uint8_t *)s + offset, chunk))
                break; /* non-blocking: never stall the primary stream */
            offset += chunk;
        }
    }
}

static void bridge_write(const char *s)
{
    if (primary_stream.write)
        primary_stream.write(s);
    if (s)
        bridge_tee(s, strlen(s));
}

static void bridge_write_all(const char *s)
{
    if (primary_stream.write_all)
        primary_stream.write_all(s);
    if (s)
        bridge_tee(s, strlen(s));
}

static bool bridge_write_char(uint8_t c)
{
    bool ok = primary_stream.write_char ? primary_stream.write_char(c) : false;
    bridge_tee((const char *)&c, 1);
    return ok;
}

static void bridge_write_n(const uint8_t *s, uint16_t len)
{
    if (primary_stream.write_n)
        primary_stream.write_n(s, len);
    bridge_tee((const char *)s, len);
}

static void install_stream_bridge(void)
{
    if (stream_wrapped)
        return;
    primary_stream = hal.stream;
    if (!primary_stream.read || !primary_stream.write)
        return;
    hal.stream.read = bridge_read;
    hal.stream.write = bridge_write;
    if (primary_stream.write_all)
        hal.stream.write_all = bridge_write_all;
    if (primary_stream.write_char)
        hal.stream.write_char = bridge_write_char;
    if (primary_stream.write_n)
        hal.stream.write_n = bridge_write_n;
    stream_wrapped = true;
}
#endif

void espnow_fluidnc_init(void)
{
    if (initialized)
        return;
    efn_init(&plugin_ctx, NULL, NULL, "grblHAL");
#if defined(ESP_PLATFORM)
    if (efn_transport_init(&plugin_ctx)) {
        plugin_ctx.io.on_rx_stream_bytes = bridge_rx_bytes;
        install_stream_bridge();
    }
#endif
    initialized = true;
}

void my_plugin_init(void)
{
    espnow_fluidnc_init();
}

#if defined(ESPNOW_FLUIDNC_ENABLE) && ESPNOW_FLUIDNC_ENABLE
void espnow_fluidnc_plugin_autoinit(void)
{
    espnow_fluidnc_init();
}
#endif

bool espnow_fluidnc_command(const char *line, char *out, size_t cap)
{
    if (!line || !out || !cap)
        return false;
    if (strcmp(line, "$espnow/pair") == 0) {
        (void)efn_pair_open(&plugin_ctx);
#if defined(ESP_PLATFORM)
        efn_transport_start_pair_scan();
#endif
        (void)strncpy(out, "[MSG:INFO: ESP-NOW: pairing enabled for 60 seconds]\r\nok\r\n", cap - 1);
        out[cap - 1] = '\0';
        return true;
    }
    if (strcmp(line, "$espnow/cancel") == 0) {
        efn_cancel(&plugin_ctx);
        (void)strncpy(out, "[MSG:INFO: ESP-NOW: pairing cancelled]\r\nok\r\n", cap - 1);
        out[cap - 1] = '\0';
        return true;
    }
    if (strcmp(line, "$espnow/list") == 0) {
        (void)strncpy(out, "[MSG:INFO: ESP-NOW: paired peer list unavailable in adapter\r\nok\r\n", cap - 1);
        out[cap - 1] = '\0';
        return true;
    }
    if (strncmp(line, "$espnow/unpair=", 15) == 0) {
        char *end;
        unsigned long index = strtoul(line + 15, &end, 10);
        if (*end || !efn_unpair(&plugin_ctx, (size_t)index))
            (void)strncpy(out, "error: invalid peer index\r\n", cap - 1);
        else
            (void)strncpy(out, "ok\r\n", cap - 1);
        out[cap - 1] = '\0';
        return true;
    }
    return false;
}
