# RC1 — stato delle tre integrazioni richieste

## 1. Peer cifrati e ripristino NVS v3

Implementato in `espnow_fluidnc_transport.c`:

- apertura del namespace NVS `espnow` e lettura dei blob `secret`, `pairs`, `pairs_tag` tramite `nvs_get_blob`;
- verifica/autenticazione e decifratura del roster delegata a `efn_nvs_load()` in `espnow_fluidnc_nvs.c`;
- creazione di `secret` solo quando la chiave NVS non esiste; un roster esistente ma non autenticabile non viene sovrascritto;
- ripristino dei peer caricati dopo `esp_now_init()`;
- `esp_now_is_peer_exist()` seguito da `esp_now_add_peer()` o `esp_now_mod_peer()`; rimozione tramite `esp_now_del_peer()`;
- `esp_now_set_pmk()` configurato con i primi 16 byte di `SHA256("fluiddial-espnow-pmk-v1")`, come `ESPNowCrypto::derivePmk()`; il digest temporaneo viene azzerato;
- `peer_addr`, `lmk`, `encrypt=true`, `channel=0`, `ifidx` impostati secondo `ESPNowChannel.cpp` di FluidNC;
- `$espnow/unpair=<index>` continua a usare `efn_unpair()` e quindi rimuove il peer radio prima di salvare il roster aggiornato.

La gestione NVS presuppone che il driver abbia già inizializzato NVS flash. Il driver snapshot contiene l'inizializzazione NVS nel componente Bluetooth; verificare che il percorso di avvio selezionato la esegua prima di `my_plugin_init()`.

## 2. Canale e interfaccia Wi-Fi

`wifi_snapshot()` replica la scelta di FluidNC `espnowInterface()`: `WIFI_MODE_AP` e `WIFI_MODE_APSTA` scelgono `WIFI_IF_AP`, `WIFI_MODE_STA` sceglie `WIFI_IF_STA`. In AP viene preferito `esp_wifi_get_config(WIFI_IF_AP, ...).ap.channel`; negli altri casi viene letto `esp_wifi_get_channel()`.

FluidNC imposta `peer.channel = 0`, non forza un canale radio indipendente e non interrompe la connessione Wi-Fi per fare channel hopping. Il pendant esegue la discovery/scansione e il controller resta sul canale operativo. La funzione `efn_transport_sync_wifi()` aggiorna i peer con `esp_now_mod_peer()` quando cambia l'interfaccia; quando cambia il canale, `channel=0` mantiene l'associazione al canale Wi-Fi corrente. Non viene chiamato `esp_wifi_set_channel()`.

## 3. Bridge stream grblHAL

`espnow_fluidnc_plugin.c` installa un wrapper su `hal.stream` preservando i callback originali:

- `read`: consuma prima il ring buffer RX statico e poi delega allo stream primario;
- RX: `stream_enqueue_realtime_command(c)` instrada prima i caratteri real-time al percorso grblHAL; solo i caratteri non real-time entrano nel ring buffer G-code;
- `write`, `write_all`, `write_char`, `write_n`: chiamano prima il callback originale e poi duplicano i byte verso i peer;
- TX ESP-NOW: i pacchetti vengono inseriti con timeout zero in una coda statica; se la coda è piena il tee scarta il pacchetto e non blocca né altera lo stream primario;
- il task FreeRTOS esegue l'invio radio; le callback ESP-NOW accodano soltanto i frame RX.

Riferimenti del driver snapshot:

- `ESP32/main/grbl/stream.h`: `stream_read_ptr`, `stream_write_ptr`, `stream_write_char_ptr`, `stream_write_n_ptr` (righe 234–241); `stream_enqueue_realtime_command()` dichiarata alla riga 510; `io_stream_t` e relativi campi stream circa righe 376–402.
- `ESP32/main/grbl/stream.c`: implementazione `stream_enqueue_realtime_command()` circa righe 235–243; inoltra a `hal.stream.enqueue_rt_command` oppure a `protocol_enqueue_realtime_command()`.
- `ESP32/main/grbl/protocol.c`: `protocol_enqueue_realtime_command()` inizia circa riga 833.
- `ESP32/main/grbl/hal.h`: membro globale `hal.stream` nella struttura HAL circa riga 677 e `extern grbl_hal_t hal` circa riga 726.
- `ESP32/main/grbl/plugins_init.h`: chiamata al weak hook `my_plugin_init()` circa righe 189–190.

Nessun file del core `grbl/` è modificato. Il wrapper mantiene il routing di uscita dello stream selezionato; il tee è best-effort e non costituisce un nuovo stream USB/Telnet/WebUI autonomo.

## Test host effettivamente eseguiti

Comando: `./tests/run_host.sh` con `gcc -std=c11 -Wall -Wextra -Werror -pedantic`.

Esito dell'ultima esecuzione:

```text
host crypto/NVS/replay tests: PASS (ECDH simulator; not a cryptographic vector test)
ESP-IDF 4.3 API stub compile-check: PASS (stubs only; not an IDF SDK build)
pairing v4 5-packet host simulation: PASS (ECDH simulator)
fragmentation/reassembly >250 bytes: PASS
ESP-NOW peer restore/add/mod/del, PMK, APSTA/STA channel/interface: PASS
stream bridge realtime/text separation and non-blocking primary TX tee: PASS
```

Il test trasporto semina un roster NVS v3 autenticato, verifica il ripristino, confronta MAC/LMK/`encrypt`/`channel`/`ifidx`, controlla `mod_peer`, cambio APSTA→STA e rimozione tramite `efn_unpair()`.

## Verifiche residue richieste in locale

- Compilazione contro gli header originali ESP-IDF 4.3 e Mbed TLS 2.x, perché nell'ambiente di generazione non sono presenti `idf.py` né l'SDK ESP-IDF; gli stub controllano le firme dichiarate ma non sostituiscono il toolchain.
- `idf.py build`, flash e prova radio fisica con FluidDial non modificato, includendo pairing, riavvio e riconnessione su STA/AP/APSTA e cambio del canale Wi-Fi.
- La suite host usa OpenSSL per SHA-256/HMAC/RNG e un ECDH deterministico simulato: non è un test vettoriale P-256 né una prova di interoperabilità crittografica. Il backend firmware da verificare è `espnow_fluidnc_crypto_esp32.c` con Mbed TLS 2.x reale.

Comandi locali:

```sh
. "$IDF_PATH/export.sh"
cd ESP32
idf.py fullclean
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## RC2 — compatibilità ESP-IDF 5.3 / Mbed TLS 3.x

Aggiornamenti RC2:

- `espnow_fluidnc_transport.c` include `esp_idf_version.h` e seleziona la firma RX tramite `ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)`: ESP-IDF 5.x riceve `const esp_now_recv_info_t *` e usa esclusivamente `recv_info->src_addr`; ESP-IDF 4.3 conserva la callback legacy con `mac_addr` diretto.
- `espnow_fluidnc_crypto_esp32.c` include `mbedtls/version.h` e seleziona `mbedtls_sha256()` / `mbedtls_sha256_hmac()` per Mbed TLS 3.x, mantenendo le API `_ret` per Mbed TLS 2.x. Le API ECP/ECDH usate non accedono a campi interni delle struct e restano tramite funzioni pubbliche. Gli output privati/temporanei sono azzerati in caso di errore; gli oggetti MPI/EC vengono liberati tramite API Mbed TLS.
- Il protocollo ESP-NOW v4, i frame radio e la serializzazione/autenticazione NVS v3 non sono stati modificati.
- `tests/stubs_idf53/` aggiunge firme ESP-IDF 5.3 e Mbed TLS 3.x per compile-check separato, oltre agli stub ESP-IDF 4.3 / Mbed TLS 2.x già presenti.

### Verifica RC2 eseguita

`./tests/run_host.sh` — PASS con `gcc -std=c11 -Wall -Wextra -Werror -pedantic`.

La suite esegue compile-check del trasporto ESP-IDF 4.3 e 5.3, del backend crypto Mbed TLS 2.x e 3.x e del plugin target; esegue inoltre tutti i test host precedenti (handshake simulato, NVS v3, frammentazione, replay, peer lifecycle e stream bridge).

Gli stub verificano compatibilità delle firme e compilazione C, non sostituiscono gli header/toolchain originali. Restano da eseguire localmente `idf.py build` con ESP-IDF 5.3, flash e test radio con FluidDial; per la retrocompatibilità, anche la build con ESP-IDF 4.3 rimane raccomandata.

## Compilazione verificata su ESP-IDF v4.4.5
- Toolchain: `xtensa-esp32-elf` (`esp-2021r2-patch5-8.4.0`), `grblHAL/ESP32` con `ESPNOW_FLUIDNC_ENABLE=1`
- Registrazione standard in `grbl/plugins_init.h` (`espnow_fluidnc_init`, simbolo forte `T` in `grbl.elf`; `my_plugin_init` rimasto `W` di `grbl/my_plugin.c`)
- Dimensione binario generato (`build/grbl.bin`): `0x6e290` byte (`0x191d70` byte liberi su partizione app `0x200000`)
- Correzioni incluse nei sorgenti: `#include "nvs_flash.h"`, variabile `efn_nvs_handle`, `#include "mbedtls/md.h"`, `#include "mbedtls/ecdh.h"`, `mbedtls_md_hmac` per Mbed TLS 2.x
- Ancora da eseguire su hardware fisico: flash su ESP32 con `WIFI_ENABLE` attivo e prova radio end-to-end con FluidDial (`$espnow/pair`, riconnessione dopo riavvio da NVS `espnow`, `$espnow/unpair`)
