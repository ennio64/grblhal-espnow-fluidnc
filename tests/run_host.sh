#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
CC=${CC:-gcc}
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. -c espnow_fluidnc_proto.c -o /tmp/efn_proto.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. -c espnow_fluidnc_nvs.c -o /tmp/efn_nvs.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -DESP_PLATFORM -Itests/stubs -I. -c espnow_fluidnc_transport.c -o /tmp/efn_transport_idf43.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -DESP_PLATFORM -Itests/stubs_idf53 -I. -c espnow_fluidnc_transport.c -o /tmp/efn_transport_idf53.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. -c espnow_fluidnc_plugin.c -o /tmp/efn_plugin.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -DESP_PLATFORM -Itests/stubs -I. -c espnow_fluidnc_plugin.c -o /tmp/efn_plugin_target_stub.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. -c espnow_fluidnc_crypto_esp32.c -o /tmp/efn_crypto_idf43_stub.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs_idf53 -I. -c espnow_fluidnc_crypto_esp32.c -o /tmp/efn_crypto_idf53_stub.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -DESP_PLATFORM -Itests/stubs_idf53 -I. -c espnow_fluidnc_plugin.c -o /tmp/efn_plugin_idf53_stub.o
$CC -std=c11 -Wall -Wextra -Werror -pedantic -I. tests/test_host.c tests/crypto_host_ref.c espnow_fluidnc_proto.c espnow_fluidnc_nvs.c -lcrypto -o /tmp/efn_host
/tmp/efn_host
printf '%s\n' 'ESP-IDF 4.3 + 5.3 / Mbed TLS 2.x + 3.x stub compile-check: PASS (stubs only; not an IDF SDK build)'
$CC -std=c11 -Wall -Wextra -Werror -pedantic -I. tests/test_handshake.c tests/crypto_host_ref.c espnow_fluidnc_proto.c -lcrypto -o /tmp/efn_handshake
/tmp/efn_handshake
$CC -std=c11 -Wall -Wextra -Werror -pedantic -I. tests/test_fragment.c tests/crypto_host_ref.c espnow_fluidnc_proto.c -lcrypto -o /tmp/efn_fragment
/tmp/efn_fragment
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. tests/test_transport.c espnow_fluidnc_transport.c espnow_fluidnc_proto.c espnow_fluidnc_nvs.c tests/crypto_host_ref.c -lcrypto -o /tmp/efn_transport_test
/tmp/efn_transport_test
$CC -std=c11 -Wall -Wextra -Werror -pedantic -Itests/stubs -I. tests/test_stream_bridge.c espnow_fluidnc_proto.c tests/crypto_host_ref.c -lcrypto -o /tmp/efn_stream_bridge
/tmp/efn_stream_bridge
