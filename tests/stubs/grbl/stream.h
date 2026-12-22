#ifndef GRBL_STREAM_H
#define GRBL_STREAM_H
#include <stdbool.h>
#include <stdint.h>
#define SERIAL_NO_DATA (-1)
typedef struct {
    void *file;
    int32_t (*read)(void);
    void (*write)(const char *);
    void (*write_all)(const char *);
    bool (*write_char)(uint8_t);
    void (*write_n)(const uint8_t *, uint16_t);
    bool (*enqueue_rt_command)(uint8_t);
} io_stream_t;
bool stream_enqueue_realtime_command(uint8_t c);
#endif
