# FluidNC / FluidDial ESP-NOW protocol specification (source audit)

**Audited sources:** `FluidNC/FluidNC/esp32/ESPNow/ESPNowChannel.{h,cpp}`, `ESPNowCrypto.{h,cpp}`, `ESPNowConfig.{h,cpp}` and `FluidDial/src/PeerLink.{h,cpp}`, `ESPNowCrypto.{h,cpp}` in the supplied archive. The host/controller and pendant agree on pairing protocol version **4**. This document describes the checked-in source, not a guessed or backward-compatible variant.

## Radio limits and packet identifiers

- ESP-NOW application payload maximum: **250 bytes**.
- Packet type byte: `01` discovery, `02` pair challenge, `03` data, `04` pair confirm, `05` realtime, `06` keepalive, `07` pair result, `08` pair complete.
- Pairing version: `4`; pairing mode: `1`.
- Pairing session ID: 16 bytes. Hostname: 32 bytes.
- ECDH: NIST P-256 / `secp256r1`; private scalar 32 bytes; uncompressed public point 65 bytes (`04 || X[32] || Y[32]`); shared secret 32 bytes.
- Pairing authentication tag: first 16 bytes of HMAC-SHA-256.
- Anti-replay tag: 8 bytes (`nonce[4] || counter[4]`).
- Data fragment header: 12 bytes; fragment data max 238 bytes; max 8 fragments/message (1904 bytes total). Fragment reassembly timeout: 3000 ms.

## Pairing packet layouts (packed, byte offsets)

All multi-byte fields in the current implementations are copied as native ESP32 `uint32_t`; ESP32 is little-endian. The v4 pairing structures themselves contain byte arrays and have no multibyte integer endianness issue.

### `DiscoveryV4Pkt` — 91 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type = `0x01` |
| 1 | 1 | version = `4` |
| 2 | 1 | mode = `1` |
| 3 | 6 | FluidDial MAC |
| 9 | 1 | FluidDial current channel |
| 10 | 16 | nonzero session ID |
| 26 | 65 | FluidDial uncompressed P-256 public key |

### `PairChallengeV4Pkt` — 124 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type = `0x02` |
| 1 | 1 | version = `4` |
| 2 | 1 | mode = `1` |
| 3 | 6 | FluidNC MAC |
| 9 | 1 | FluidNC operational channel |
| 10 | 1 | discovery channel echoed as dial_channel |
| 11 | 16 | session ID |
| 27 | 65 | FluidNC uncompressed P-256 public key |
| 92 | 32 | NUL-padded/truncated hostname |

### `PairConfirmV4Pkt` — 41 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type = `0x04` |
| 1 | 1 | version = `4` |
| 2 | 1 | mode = `1` |
| 3 | 6 | FluidDial MAC |
| 9 | 16 | session ID |
| 25 | 16 | HMAC-SHA256(pairing LMK, bytes 0..24), truncated |

### `PairResultV4Pkt` — 74 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type = `0x07` |
| 1 | 1 | version = `4` |
| 2 | 1 | mode = `1` |
| 3 | 6 | FluidNC MAC |
| 9 | 1 | FluidNC operational channel |
| 10 | 16 | session ID |
| 26 | 32 | hostname |
| 58 | 16 | HMAC-SHA256(pairing LMK, bytes 0..57), truncated |

### `PairCompleteV4Pkt` — 41 bytes

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type = `0x08` |
| 1 | 1 | version = `4` |
| 2 | 1 | mode = `1` |
| 3 | 6 | FluidDial MAC |
| 9 | 16 | session ID |
| 25 | 16 | HMAC-SHA256(pairing LMK, bytes 0..24), truncated |

The source contains compile-time size assertions for all five layouts. Do not add a custom radio header, framing byte, or protocol discriminator.

## Key derivation and authentication

1. Pairing-window LMK = first 16 bytes of `SHA256("fluidnc-espnow-pairing-window-v1")`.
2. ESP-NOW PMK = first 16 bytes of `SHA256("fluiddial-espnow-pmk-v1")`.
3. Each side generates a fresh P-256 ECDH key pair. The shared secret is the 32-byte ECDH result.
4. Session LMK = first 16 bytes of `HMAC-SHA256(key=pairing_window_lmk, data=label || shared_secret || discovery_packet_bytes || challenge_packet_bytes)`, where label is the exact byte string `"fluidnc-espnow-pairing-session-v1"` (no terminating NUL). Transcript order is Discovery then Challenge, exact packed bytes.
5. PairConfirm, PairResult and PairComplete authenticate their packet prefix (everything before `auth_tag`) using HMAC-SHA256 keyed by the session LMK, truncated to 16 bytes.
6. ESP-NOW peer encryption uses that session LMK as the peer LMK and the derived PMK as ESP-NOW PMK. Pairing discovery/challenge/confirm/result/complete exchange occurs before the encrypted peer is activated.
7. Private scalar, ECDH shared secret, temporary LMKs, HMAC intermediates and temporary packet copies are zeroized after use. FluidNC's source uses `secureZero`; its IDF 6 path uses PSA Crypto, older IDFs use Mbed TLS legacy APIs.

## Pairing state machine and timing

- Pairing window: 60,000 ms; activated by the host command; cancel closes it. Host checks current radio channel/interface at runtime. AP/AP+STA uses `WIFI_IF_AP`; otherwise `WIFI_IF_STA`. Channel comes from AP config, then Wi-Fi channel, then `esp_wifi_get_channel`.
- FluidDial scans channels in exact order `{6,11,1,2,3,4,5,7,8,9,10,12,13}` and broadcasts discovery on its probe cadence (250 ms beacon interval in the Dial source). Discovery packet contains current channel, fresh nonzero session ID and public key.
- Host accepts discovery only while window active, only exact 91-byte v4/mode-1 packets, matching source MAC, nonzero session ID, channel 1..14, and uncompressed P-256 key marker `04`.
- Host rejects a new peer when roster full (8), and rejects re-pair from a currently connected peer. It builds Challenge with host MAC/current channel/dial channel/session/public key/hostname; computes session LMK; temporarily adds an unencrypted peer and sends Challenge.
- Host pairing transaction states: `Idle -> AwaitConfirm -> ReadyResult -> AwaitComplete -> Idle`. Handshake timeout is 10,000 ms. Challenge/confirm retry cadence is 300 ms on the relevant endpoint; pairing discovery cadence is 100 ms on host transaction retry path. Dial waits up to 5,000 ms for result; PairComplete retries at 100 ms, up to 3 attempts. Host retries PairResult every 300 ms. Exact retry gates and state transitions are implemented in source and should be ported verbatim, not approximated.
- On valid Confirm, host creates authenticated PairResult. Dial validates result, activates encrypted peer, persists its machine profile, and sends authenticated PairComplete. Host validates PairComplete, registers encrypted peer, persists MAC+LMK, closes pairing window and clears temporary secrets.
- Pairing command text in FluidNC: `ESPNow/Pair`, `ESPNow/Cancel`, `ESPNow/List`, `ESPNow/Unpair`; pairing success message is `ESP-NOW: pairing enabled for 60 seconds`; cancel message `ESP-NOW: pairing cancelled`; unpair index 0 clears whitelist; valid positive index is one-based. grblHAL command syntax requested by this port is an adapter surface and is not a FluidNC wire-level packet.

## Data, realtime and keepalive

### DATA (`0x03`)

| Offset | Size | Field |
|---:|---:|---|
| 0 | 1 | type `0x03` |
| 1 | 4 | receiver's current challenge nonce (native ESP32 little-endian uint32) |
| 5 | 4 | sender monotonic counter (native ESP32 little-endian uint32) |
| 9 | 1 | message sequence |
| 10 | 1 | fragment index, zero-based |
| 11 | 1 | total fragments, 1..8 |
| 12 | 0..238 | fragment bytes |

Each fragment has its own fresh anti-replay counter/tag. The sender increments an 8-bit sequence per logical message. The receiver validates replay state before reassembly; fragments from a different sequence or older than 3 s reset partial assembly. On complete reassembly, message bytes are concatenated in fragment-index order and a newline is appended only if the final fragment did not already end in LF. FluidNC output batches until LF or 1024 bytes, then fragments. If a message exceeds eight fragments it is truncated to eight fragments in the source.

### REALTIME (`0x05`)

Exactly 10 bytes: type, nonce[4], counter[4], one grbl/FluidNC realtime command byte. Only bytes accepted by FluidDial's `is_realtime_command()` are passed onward. Safety commands Reset, FeedHold, SafetyDoor and JogCancel are prioritized to the front of the RX queue; JogCancel flushes pending RX. A motion barrier rejects DATA counters at or below the most recent safety realtime counter.

### KEEPALIVE (`0x06`)

- Plain synchronization keepalive: exactly 5 bytes: type + advertised receiver nonce (4 bytes). Nonzero new nonce resets session synchronization, sender counter, replay state and connection timers, and causes a new receiver challenge to be issued.
- Authenticated keepalive: exactly 14 bytes: type + advertised nonce (4) + anti-replay tag (nonce[4]+counter[4]) + one flags byte. `KEEPALIVE_SESSION_CONFIRMED = 0x01`. A valid authenticated keepalive proves session possession and refreshes authenticated peer state.
- Pendant idle timeout: 10,000 ms. Keepalive interval on FluidDial: 2,000 ms. Synchronization retry: 300 ms; synchronization timeout: 3,000 ms; reconnect probe: 1,000 ms.

## Anti-replay algorithm

Each peer has a fresh nonzero 32-bit receiver challenge nonce. Sender's 8-byte anti-replay tag is raw little-endian nonce then raw little-endian counter; counter increments from 1. Receiver requires nonce equal its current challenge and counter nonzero. Replay window stores highest counter plus a 64-bit bitmap. New high counters shift bitmap by delta (or clear for delta >=64) and set bit 0. Older counters within 63 are accepted once only. Older counters >=64 behind are rejected; every eighth such underflow increments a counter and, if more than 3000 ms since last regeneration, receiver rotates its challenge nonce. Replay state resets when challenge nonce changes.

## Persistence as implemented by FluidNC

FluidNC uses NVS namespace `espnow`, keys `pairs`, `pairs_tag`, `secret`. Up to 8 records, each record is `{ peer_mac[6], lmk[16] }`. Stored list format version is 3. Stored list is authenticated with HMAC-SHA256 and the stored LMKs are XOR-wrapped with per-peer pads derived from HMAC-SHA256; labels are exact `fluidnc-espnow-pairing-store-auth-v1` and `fluidnc-espnow-pairing-store-wrap-v1`. A 32-byte storage secret is stored separately in `secret`. The record tag is truncated to 16 bytes. This is not equivalent to simply storing a plaintext peer array. FluidDial's own profile storage is a separate `Preferences` namespace `fluidespnow`.

## Important porting constraints discovered

- The supplied grblHAL ESP32 driver README targets **ESP-IDF v4.3**; its `wifi.c` owns Wi-Fi init/start/mode/config and NVS flash lifecycle. ESP-NOW must attach to that existing stack; it must not independently initialize or reconfigure Wi-Fi.
- The grblHAL stream interface exposes `hal.stream.read/write/write_n/write_char`, but no general-purpose public “inject bytes into currently selected input stream” API was found in the inspected headers. `enqueue_realtime_command()` is for realtime commands only. A correct RX bridge needs an explicit bounded stream integration design that preserves parser/realtime semantics; callbacks must only queue packets.
- `grbl.on_unknown_sys_command` signature in this tree is `status_code_t (*)(sys_state_t, char *)`; `grbl.on_report_options` is `void (*)(bool)`. Both are chainable by saving the prior callback.
- `ESP32/main/CMakeLists.txt` selects `my_plugin.c` when `AddMyPlugin` is enabled or a root `main/my_plugin.c` exists; otherwise it compiles `grbl/my_plugin.c`. `grbl/plugins_init.h` is the documented plugin init aggregation point.
- IDF is not installed in the execution environment (`idf.py: command not found`). No claim of firmware build success is made.

### NVS v3 exact in-memory record layout

The checked-in FluidNC declaration is `StoredPairingList { uint8_t version; uint8_t count; uint8_t reserved[2]; ESPNowPairingRecord records[8]; }`; `ESPNowPairingRecord` is `{ uint8_t peer_mac[6]; uint8_t lmk[16]; }`. On the ESP32 ABI this is 180 bytes: offsets 0 version, 1 count, 2..3 reserved, then eight 22-byte records beginning at offset 4. Unused records and reserved bytes are zeroed by the source initializer. The tag is `HMAC-SHA256(secret[32], "fluidnc-espnow-pairing-store-auth-v1" || stored_list[180])`, truncated to 16 bytes. For each record, `pad = HMAC-SHA256(secret[32], "fluidnc-espnow-pairing-store-wrap-v1" || peer_mac[6])[0..15]`; stored LMK is `plain_lmk XOR pad`. The 32-byte `secret` is stored independently in namespace `espnow`, key `secret`. Blob keys are exactly `pairs` (180 bytes) and `pairs_tag` (16 bytes). Authentication is checked over the wrapped blob before LMKs are unwrapped.

**Porting caveat:** the v3 structure is an ESP32 ABI layout (byte arrays plus four-byte prefix); do not serialize it by inventing a different packed or endian-converted format. The supplied C port has a compile-time 180-byte assertion and matches the labels/ordering, but its NVS driver adapter is not yet a full implementation of FluidNC's open/erase/error handling.

### Implementation boundary

The C files in this source package are an integration foundation. The host handshake uses a simulated ECDH backend and is not a cryptographic vector or FluidDial interoperability test. Do not infer full wire compatibility from the host state-machine test.

## RC1: peer ESP-NOW e policy del canale

FluidNC `ESPNowChannel.cpp` configura i peer cifrati con `peer.encrypt = true`, `peer.channel = 0` e `peer.ifidx = espnowInterface()`. `espnowInterface()` sceglie `WIFI_IF_AP` sia in AP sia in APSTA, altrimenti `WIFI_IF_STA`. `registerPeer()` elimina il peer preesistente e lo aggiunge con `esp_now_add_peer()`. Il trasporto C usa `esp_now_is_peer_exist()` e `esp_now_mod_peer()` per l'aggiornamento in-place, `esp_now_add_peer()` per peer nuovi e `esp_now_del_peer()` per la rimozione; la configurazione wire/radio risultante conserva `channel=0`, `encrypt=true` e l'interfaccia selezionata.

La finestra di pairing FluidNC non sposta il controller su canali alternativi: il controller resta sul canale operativo Wi-Fi. Il client FluidDial effettua la discovery/scansione e il controller comunica il canale corrente nei pacchetti pairing. Perciò il trasporto non invoca `esp_wifi_set_channel()`. Quando cambia l'interfaccia Wi-Fi, i peer sono aggiornati tramite `esp_now_mod_peer()`; quando cambia il canale, `channel=0` fa seguire il canale dell'interfaccia.

FluidNC configura inoltre la PMK ESP-NOW prima di registrare le callback: `ESPNowCrypto::derivePmk()` calcola SHA-256 dell’etichetta ASCII `fluiddial-espnow-pmk-v1` e usa i primi 16 byte con `esp_now_set_pmk()`. RC1 replica tale derivazione e azzera il digest temporaneo dopo la chiamata.

## Build compatibility note (RC2; wire format unchanged)

The implementation supports the ESP-IDF 4.3 legacy ESP-NOW RX callback and the ESP-IDF 5.x `esp_now_recv_info_t` callback. Mbed TLS 2.x uses the `_ret` SHA-256/HMAC entry points; Mbed TLS 3.x uses the unsuffixed public entry points. These are compile-time backend selections only and do not change ESP-NOW v4 packet bytes, pairing state transitions, key derivation, or NVS v3 blobs.
