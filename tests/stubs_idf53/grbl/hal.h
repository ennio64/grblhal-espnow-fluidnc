#ifndef GRBL_HAL_H
#define GRBL_HAL_H
#include "stream.h"
typedef struct { io_stream_t stream; } grbl_hal_t;
extern grbl_hal_t hal;
#endif
