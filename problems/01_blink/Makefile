# problems/01_blink/Makefile — сборка проекта 01_blink (см. TASK.md).
#
# Цели:
#   make            — собрать build/firmware.elf и build/firmware.bin
#   make flash      — прошить плату через ST-LINK/V2-B (st-flash)
#   make size       — показать размеры секций
#   make clean      — удалить каталог build/
#
# Инструменты, флаги и шаблонные правила — в ../../common/common.mk.

PROJECT := 01_blink

include ../../common/common.mk

# Цель по умолчанию: просто `make` собирает прошивку.
.DEFAULT_GOAL := all

.PHONY: all build flash clean

# «Собрать всё» = получить плоский бинарник для прошивки.
all: build

build: $(BIN)

# Прошивка: st-flash пишет firmware.bin во Flash начиная с 0x08000000
# (FLASH_ADDR из common.mk) и сбрасывает плату (--reset).
flash: $(BIN)
	st-flash --reset write $< $(FLASH_ADDR)

clean:
	rm -rf $(BUILD_DIR)
