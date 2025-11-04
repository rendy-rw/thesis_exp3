# Makefile di package/lora_parser/
include $(TOPDIR)/rules.mk

APP_TITLE:=LoRa Binary Parser
APP_VERSION:=1.0
APP_PKG_NAME:=lora_parser

# Lokasi file C
SRC_DIR:=./src

# Kompilasi program C statis
TARGET_LDFLAGS += -static

# Nama executable yang akan dibuat
define Build/Compile
    $(TARGET_CC) $(TARGET_CFLAGS) \
        -o $(BIN_DIR)/lora_parser $(SRC_DIR)/parser.c
endef

$(eval $(call BuildPackage,$(APP_PKG_NAME)))