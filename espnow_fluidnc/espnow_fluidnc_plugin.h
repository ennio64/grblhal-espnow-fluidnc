#ifndef ESPNOW_FLUIDNC_PLUGIN_H
#define ESPNOW_FLUIDNC_PLUGIN_H
#include "espnow_fluidnc_proto.h"
void espnow_fluidnc_init(void);void my_plugin_init(void);
bool espnow_fluidnc_command(const char*,char*,size_t);
#endif
