# grblhal-espnow-fluidnc

Plugin nativo C di terze parti per il driver ESP32 di **grblHAL** che implementa il protocollo **ESP-NOW v4 di FluidNC** (pairing, cifratura, persistenza NVS `espnow` v3 e bridge stream bidirezionale con gestione separata dei caratteri real-time).

## Installazione nel driver ESP32 di grblHAL

1. Copiare la cartella `espnow_fluidnc/` dentro `ESP32/main/`.
2. Aggiungere in `ESP32/main/grbl/plugins_init.h` nella sezione *Third party plugin definitions*:
   ```c
   #if ESPNOW_FLUIDNC_ENABLE
       extern void espnow_fluidnc_init (void);
       espnow_fluidnc_init();
   #endif
   ```
3. Aggiungere i 5 sorgenti in `ESP32/main/CMakeLists.txt` prima di `idf_component_register(...)` e includere `"espnow_fluidnc"` in `INCLUDE_DIRS`:
   ```cmake
   list(APPEND SRCS
       "espnow_fluidnc/espnow_fluidnc_proto.c"
       "espnow_fluidnc/espnow_fluidnc_nvs.c"
       "espnow_fluidnc/espnow_fluidnc_transport.c"
       "espnow_fluidnc/espnow_fluidnc_plugin.c"
       "espnow_fluidnc/espnow_fluidnc_crypto_esp32.c")
   ```
4. Abilitare `ESPNOW_FLUIDNC_ENABLE=1` (e il Wi-Fi in `my_machine.h`).

## Comandi di console

* `$espnow/pair` — apre la finestra di pairing da 60 secondi sul canale Wi-Fi attivo
* `$espnow/cancel` — annulla il pairing in corso
* `$espnow/list` — elenca i peer salvati nel namespace NVS `espnow`
* `$espnow/unpair=<index>` — rimuove il peer indicato

## Stato e documentazione

* `PROTOCOL_SPEC.md` — specifiche del protocollo ESP-NOW v4 e formato NVS v3
* `IMPLEMENTATION_STATUS.md` — stato della compilazione (ESP-IDF v4.4.5) e delle verifiche su hardware con FluidDial
