ifdef PS5_PAYLOAD_SDK
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
else
$(error Set PS5_PAYLOAD_SDK to the official ps5-payload-dev SDK)
endif
CFLAGS := -std=c11 -O2 -Wall -Wextra -Werror -Wno-misleading-indentation -DHUB_EMBEDDED -Isrc -Ibuild -Ibuild/sqlite
SOURCES := src/server.c src/storage.c src/sha256.c src/saves.c src/usb.c src/posix.c src/installer.c shortcut/background.c shortcut/icons.c shortcut/patch.c shortcut/media.c
.PHONY: all clean
all: build/PSN-HUB-Manager.elf build/PSN-HUB-Manager-preflight.elf
build/PSN-HUB-Manager.elf: $(SOURCES) src/hub.h build/dashboard.h build/theme_engine.h build/sqlite3.o
	$(CC) $(CFLAGS) -o $@ $(SOURCES) build/sqlite3.o -lkernel_sys
build/PSN-HUB-Manager-preflight.elf: $(SOURCES) src/hub.h build/dashboard.h build/theme_engine.h build/sqlite3.o
	$(CC) $(CFLAGS) -DHUB_UNIFIED_PREVIEW=8090 -o $@ $(SOURCES) build/sqlite3.o -lkernel_sys
clean:
	rm -f build/PSN-HUB-Manager-native.elf build/manager-host build/dashboard.h

# Separately named worker build. The normal Manager target does not require TLS libraries.
TRANSFER_CURL_LIBS ?= -lcurl -lpsl -lssl -lcrypto -lzstd -lz
build/transfer_oracle.h: tools/embed-transfer-oracle.py $(TRANSFER_ORACLE_ELF)
	@test -n "$(TRANSFER_ORACLE_ELF)" || { echo "Set TRANSFER_ORACLE_ELF"; exit 1; }
	python3 tools/embed-transfer-oracle.py "$(TRANSFER_ORACLE_ELF)" $@
build/transfer_ca.h: tools/embed-transfer-ca.py $(TRANSFER_CA_BUNDLE)
	@test -n "$(TRANSFER_CA_BUNDLE)" || { echo "Set TRANSFER_CA_BUNDLE to a trusted PEM CA bundle"; exit 1; }
	python3 tools/embed-transfer-ca.py "$(TRANSFER_CA_BUNDLE)" $@
build/PSN-HUB-Manager-worker.elf: $(SOURCES) src/transfer_worker.c src/transfer_worker.h src/hub.h build/dashboard.h build/save_engine.h build/theme_engine.h build/transfer_oracle.h build/transfer_ca.h build/sqlite3.o
	@test -n "$(TRANSFER_CURL_DIR)" || { echo "Set TRANSFER_CURL_DIR to a PS5 libcurl prefix"; exit 1; }
	$(CC) $(CFLAGS) -DHUB_TRANSFER_WORKER -I"$(TRANSFER_CURL_DIR)/include" -o $@ $(SOURCES) src/transfer_worker.c build/sqlite3.o -L"$(TRANSFER_CURL_DIR)/lib" $(TRANSFER_CURL_LIBS) -lkernel_sys -lpthread
