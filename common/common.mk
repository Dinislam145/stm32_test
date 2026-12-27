# common/common.mk — общие настройки и правила сборки для всех проектов.
#
# Подключается из Makefile проекта:
#     include ../../common/common.mk
#
# Ожидается, что в каталоге проекта есть:
#     src/*.cpp — исходники проекта;
#     inc/      — заголовки проекта.
# Каталог сборки — build/ (относительно Makefile проекта), артефакты:
#     build/firmware.elf, build/firmware.bin, build/firmware.map.
#
# Смысл файла: одинаковые toolchain, флаги и правила для всех projects/NN_*,
# чтобы не дублировать их в каждом Makefile.

# --- Пути ---
# $(lastword $(MAKEFILE_LIST)) — путь к этому файлу в момент его подключения.
# abspath + dir дают абсолютный путь к каталогу common/; patsubst убирает
# завершающий «/», чтобы ниже писать $(COMMON_DIR)/inc.
COMMON_DIR := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))

# Каталог для объектных файлов и прошивки (относительно Makefile проекта).
BUILD_DIR ?= build

# --- Инструменты (ARM GNU Toolchain 16.2) ---
CROSS   ?= arm-none-eabi-
CXX     := $(CROSS)g++
OBJCOPY := $(CROSS)objcopy
SIZE    := $(CROSS)size

# --- Флаги компиляции (AGENTS.md §3.7) ---
# -mcpu=cortex-m4 -mthumb — архитектура ядра и набор команд Thumb-2.
# -mfloat-abi=soft        — FPU пока не используем (AGENTS.md §1).
MCU_FLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft

# -std=c++20                   — стандарт C++ (AGENTS.md §3.7).
# -Og -g                       — оптимизация «для отладки» + отладочная информация DWARF.
# -Wall -Wextra -Werror        — все предупреждения, и они же ошибки.
# -fno-exceptions -fno-rtti    — bare-metal: без исключений и RTTI.
# -fno-threadsafe-statics      — без «потокобезопасной» инициализации статиков
#                                (лишний код в bare-metal).
# -fno-use-cxa-atexit          — не генерировать вызовы деструкторов на выходе
#                                (атexit/деструкторы статиков не поддерживаем).
# -ffunction-sections -fdata-sections — каждая функция/переменная в своей секции,
#                                чтобы линкер с --gc-sections мог выкинуть
#                                неиспользуемое.
CXXFLAGS := -std=c++20 $(MCU_FLAGS) -Og -g \
            -Wall -Wextra -Werror \
            -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit \
            -ffunction-sections -fdata-sections

# Заголовки проекта (inc/) и общие заголовки МК (common/inc/).
CPPFLAGS := -Iinc -I$(COMMON_DIR)/inc

# --- Флаги линковки ---
LDSCRIPT := $(COMMON_DIR)/ld/stm32f429zi.ld

# -T $(LDSCRIPT)        — наш линкер-скрипт (карта памяти, секции, символы).
# -nostdlib             — не подключать crt0/libc/libstdc++: старт у нас свой
#                         (startup.cpp), стандартная библиотека не нужна.
# -Wl,--gc-sections     — выбросить неиспользуемые секции.
# -Wl,-Map=...          — карта размещения: что куда легло (удобно проверять).
# -Wl,--no-warn-rwx-segments — глушит предупреждение ld о LOAD-сегменте с
#   правами RWX: в ld-скрипте RAM объявлена rwx, а .data имеет VMA в RAM и
#   LMA во Flash — для нас это нормально.
LDFLAGS := -T $(LDSCRIPT) -nostdlib \
           -Wl,--gc-sections -Wl,-Map=$(BUILD_DIR)/firmware.map \
           -Wl,--no-warn-rwx-segments

# Начальный адрес Flash для прошивки (RM0090, гл. 2, Table 1: Flash с 0x08000000).
FLASH_ADDR ?= 0x08000000

# --- Исходники и объектные файлы ---
# Исходники проекта: все .cpp из src/.
PROJECT_SRCS ?= $(wildcard src/*.cpp)

# Общие исходники: все .cpp из common/src/ (startup.cpp, позже утилиты).
COMMON_SRCS := $(wildcard $(COMMON_DIR)/src/*.cpp)

# src/main.cpp -> build/main.o;
# common/src/startup.cpp -> build/common/startup.o (подкаталог common/,
# чтобы имена общих файлов не конфликтовали с файлами проекта).
PROJECT_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(PROJECT_SRCS))
COMMON_OBJS  := $(patsubst $(COMMON_DIR)/src/%.cpp,$(BUILD_DIR)/common/%.o,$(COMMON_SRCS))
OBJS         := $(PROJECT_OBJS) $(COMMON_OBJS)

ELF := $(BUILD_DIR)/firmware.elf
BIN := $(BUILD_DIR)/firmware.bin

# --- Правила ---
# Шаблонное правило: src/%.cpp -> build/%.o.
# $< — prereq (исходник), $@ — цель (объектный файл).
# @mkdir -p $(dir $@) — создать каталог для .o, если его ещё нет.
$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Шаблонное правило: common/src/%.cpp -> build/common/%.o.
$(BUILD_DIR)/common/%.o: $(COMMON_DIR)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# Линковка: объектные файлы + линкер-скрипт -> firmware.elf.
# Линкуем через драйвер g++ (он сам вызывает ld и понимает -Wl,...).
$(ELF): $(OBJS) $(LDSCRIPT)
	@mkdir -p $(dir $@)
	$(CXX) $(MCU_FLAGS) $(LDFLAGS) $(OBJS) -o $@

# ELF -> плоский бинарник для прошивки (без ELF-заголовков и отладки).
$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

# Размеры секций: удобно проверять, что прошивка помещается во Flash.
.PHONY: size
size: $(ELF)
	$(SIZE) $<
