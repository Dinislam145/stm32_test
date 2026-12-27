# ROADMAP.md — план обучения и проектов

> **Статус:** v0.2 (2026-12-27: `01_blink` выполнен; дополняется по мере прохождения проектов).
> **Источник структуры обучения:** [cpq/bare-metal-programming-guide](https://github.com/cpq/bare-metal-programming-guide)
> (MIT, Sergey Lyubka, ~5k звёзд). Гайд написан под **Nucleo-F429ZI**, у нас —
> **STM32F429I-DISC1** (MB1075 E01), тот же МК STM32F429ZIT6, что позволяет брать
> теорию и приёмы оттуда, но с адаптацией пинов, тактирования и периферии.

## 1. Зачем этот файл

- Дать агенту и пользователю **общий план проектов** и цели каждого шага.
- Связать материал гайда с **нашей документацией**: `stm32/dm00031020.pdf` (RM0090),
  `stm32/DS_stm32f429zi.pdf` (DS9405), `stm32/um1670-...pdf` (UM1670).
- Фиксировать, **что берём из гайда, а что делаем иначе** (без HAL/CMSIS-заглушек,
  своя плата, свои пины, другой отладчик).

## 2. Анализ гайда cpq/bare-metal-programming-guide

### 2.1. Подход

- Цель гайда: показать, как МК работает без фреймворков (Cube, Keil, Arduino) —
  GCC + даташит; в конце объясняется, как устроены сами фреймворки.
- Один и тот же МК-класс: STM32F429 (Cortex-M4F, 2 МБ Flash, 192 КБ основной SRAM
  + 64 КБ CCM).
- Код — на C, минималистичный, «в одном файле» на ранних шагах; затем выносится
  в `hal.h`, `startup.c`, `syscalls.c`, `sysinit.c`.
- Каждый шаг — законченный проект с `Makefile`, который можно собрать и прошить.

### 2.2. Структура репозитория гайда

```
README.md                 — текст всего гайда (есть zh-CN, tr-TR переводы)
steps/                    — пошаговые проекты, от минимальной прошивки к web-серверу
  step-0-minimal/
  step-1-blinky/
  step-2-systick/
  step-3-uart/
  step-4-printf/
  step-5-cmsis/
  step-6-clock/
  step-7-webserver/       — nucleo-f429zi/, pico-w5500/, ek-tm4c1294xl/
templates/                — шаблоны для разных плат: blinky, cli, lfs, webui
images/                   — схемы и скриншоты
.github/workflows/        — CI: сборка всех примеров, аппаратные тесты через vcon.io
```

### 2.3. Шаги гайда

| Шаг | Тема | Ключевые идеи и код | Файлы |
|---|---|---|---|
| `step-0-minimal` | Минимальная прошивка | Векторная таблица `tab[16 + 91]` (16 ядерных + 91 обработчик STM32F429, RM0090 Table 63), `_estack`, `_reset` с `__attribute__((naked, noreturn))`, секция `.vectors`; `link.ld` (flash `0x08000000` 2048k, sram `0x20000000` 192k), символы `_sdata/_edata/_sidata/_sbss/_ebss`; перенос `.data` и обнуление `.bss`; `arm-none-eabi-objcopy -O binary`; `st-flash --reset write ... 0x8000000`; Makefile (`build`, `flash`, `clean`) | `main.c`, `link.ld`, `Makefile` |
| `step-1-blinky` | Мигание LED | `BIT(x)`, кодирование пина `PIN(bank, num)` (`uint16_t`: старший байт — банк, младший — номер), `PINBANK()`, `PINNO()`; структура `struct gpio { MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2] }`, `#define GPIO(bank) ((struct gpio *)(0x40020000 + 0x400 * bank))`; `struct rcc` по `0x40023800`, `RCC->AHB1ENR |= BIT(bank)` — включение тактирования порта; `gpio_set_mode()` через `MODER`; `gpio_write()` через `BSRR`; `spin(count)` — задержка пустым циклом | `main.c` |
| `step-2-systick` | SysTick-прерывание | `struct systick { CTRL, LOAD, VAL, CALIB }` по `0xE000E010`; `SysTick_Handler` в слоте 15 векторной таблицы; `volatile uint32_t s_ticks` (обновляется в прерывании); `systick_init(ticks)`; `timer_expired()` — неблокирующий таймер в superloop | `main.c` |
| `step-3-uart` | UART через ST-LINK | `struct uart { SR, DR, BRR, CR1, CR2, CR3, GTPR }`, адреса USART1/2/3; включение тактирования USART в `RCC->APB2ENR/APB1ENR`; перевод пинов в `AF` и настройка `AFR` (`gpio_set_af()`); `BRR = FREQ / baud`; `CR1` — UE, RE, TE; опрос `TXE`/`RXNE`; `uart_write_byte/buf()` | `main.c` |
| `step-4-printf` | `printf` → UART | newlib; перенаправление IO через `_write()`; заглушки syscalls (`_sbrk`, `_fstat`, `_close`, `_isatty`, `_read`, `_lseek`); `--specs nano.specs`; вынос кода в `hal.h`, `startup.c`, `syscalls.c` | `main.c`, `hal.h`, `startup.c`, `syscalls.c`, `link.ld`, `Makefile` |
| `step-5-cmsis` | CMSIS-заголовки | ARM `CMSIS_5` + ST `cmsis_device_f4`; `GPIO_TypeDef`, `USART_TypeDef`, `SysTick_Config()`, стартап-файл от ST, вызов `SystemInit()` | `hal.h`, `main.c`, `Makefile` |
| `step-6-clock` | PLL на 180 МГц | HSI 16 МГц → PLL (PLLM/N/P); `FLASH->ACR` — latency 5 WS + prefetch/caches (биты 8, 9); прескулеры APB1/APB2 (APB1 ≤ 45 МГц, APB2 ≤ 90 МГц); `SystemInit()` в `sysinit.c`; пересчёт `BRR` UART по частоте шины; `SysTick_Config(SystemCoreClock / 1000)` | `sysinit.c`, `hal.h` |
| `step-7-webserver` | Ethernet + Mongoose | LAN8720a (RMII), тактирование ETH, IRQ; **weak-алиасы** обработчиков (`DefaultIRQHandler`, `WEAK_ALIAS`, `__attribute__((weak, alias(...)))`) — можно переопределять обработчики без правки таблицы; Mongoose (HTTP/WebSocket/MQTT) | `step-7-webserver/nucleo-f429zi/` |
| CI | Автосборка/тесты | GitHub Actions: `make -C step-N`; аппаратные тесты через `vcon.io` (ESP32 + SWD/UART) | `.github/workflows/test.yml` |
| `templates` | Шаблоны | blinky / cli (UART-команды, hexdump RAM) / lfs (littlefs во Flash) / webui — для разных плат | `templates/...` |

### 2.4. Приёмы из гайда, которые берём на вооружение

- Периферия как структура из `volatile uint32_t`-полей по базовому адресу +
  макрос базового адреса (у нас — по `CODE_STYLE.md`: поля регистровых структур
  ровно как в RM0090, `RCC->AHB1ENR`).
- Работа с битами: `&= ~(маска << сдвиг)` затем `|= значение << сдвиг`; `BIT(x)`.
- `PIN(bank, num)` — компактное кодирование «банк + номер» в `uint16_t`.
- `BSRR` для атомарной установки/сброса вывода.
- `volatile` для всего, что меняется в прерывании или железом.
- Неблокирующий `timer_expired()` и superloop.
- Своя стартовая обвязка на C (`naked`, `noreturn`, `.vectors`) и линкер-скрипт.
- `SystemInit()`, вызываемый из стартапа до `main()`.
- `__attribute__((weak, alias(...)))` для обработчиков прерываний — пригодится
  начиная с EXTI/SysTick.
- Makefile-цели `build`, `flash`, `clean` (у нас `flash` будет через OpenOCD/GDB
  или `st-flash` — решим при установке тулчейна).
- Идея CLI-шаблона (команды по UART, управление LED, hexdump RAM) — хорошее
  закрепление после проекта с `printf`.

## 3. Адаптация под нашу плату (STM32F429I-DISC1, MB1075 E01)

### 3.1. Nucleo-F429ZI (гайд) против STM32F429I-DISC1 (наша)

| Аспект | Гайд (Nucleo-F429ZI, MB1137) | Наша плата (MB1075 E01) | Документ |
|---|---|---|---|
| МК | STM32F429ZIT6, Cortex-M4F | тот же STM32F429ZIT6, LQFP144 | DS9405 |
| Flash | 2 МБ @ `0x08000000` | то же | RM0090 гл. 2,3 |
| SRAM | 192 КБ @ `0x20000000` (SRAM1 112 + SRAM2 16 + SRAM3 64), CCM 64 КБ @ `0x10000000` — гайд CCM не использует | то же | RM0090 §2.3.1, DS9405 |
| LED | PB0 (зелёный), PB7 (синий), PB14 (красный) | LD3 — **PG13** (зелёный), LD4 — **PG14** (красный); LD5 — PB13, LD6 — PC5 (USB) | UM1670 §7.5, Table 7 |
| UART к ST-LINK | USART3: PD8 (TX), PD9 (RX), AF7, шина APB1 | **USART1: PA9 (TX), PA10 (RX)**, AF7, шина APB2; VCP включён через SB11/SB15 (на DISC1 ON) | UM1670 §7.3.3, Table 7; DS9405 Table 12 |
| Кнопка USER | B1 USER — PC13 | **B1 USER — PA0** (SB2 ON) | UM1670 §7.6 |
| HSE | 8 МГц (MCO ST-LINK / кварц); гайд для простоты стартует от HSI 16 МГц | кварц X3 8 МГц (по умолчанию E01: SB18 OFF, SB19 ON — проверить на плате) | UM1670 §7.12 |
| Ethernet | LAN8720a (RMII) + Mongoose | **нет**; зато LCD 2.4" (LTDC), SDRAM 8 МБ (FMC), гироскоп I3G4250D (SPI5), тач SX8651 (I2C), USB OTG FS | UM1670 §7.7–7.10 |
| Отладка | ST-LINK + Segger Ozone | ST-LINK/V2-B (SWD, CN2); наш план — **OpenOCD + arm-none-eabi-gdb** | UM1670 §7.3 |
| Заголовки | свои → в `step-5-cmsis` переходят на CMSIS/ST | **только свои по RM0090**; `core_cm4.h` позже для NVIC/SCB; `stm32f429xx.h` запрещён (AGENTS.md §1) | — |

### 3.2. Что берём / что не берём

**Берём:**
- структуру обучения (минимальная прошивка → GPIO → SysTick → UART → printf →
  отладка → тактирование);
- приёмы из §2.4, линкер-скрипт и стартап-обвязку, Makefile-подход, работу с newlib.

**Не берём / меняем:**
- язык: гайд на C, мы пишем на **C++** (приёмы и регистровый доступ те же,
  файлы `.cpp`/`.hpp`, стартовая обвязка/векторная таблица — `extern "C"`);
- пины Nucleo (PB0/PB7/PB14, USART3 PD8/PD9, PC13) → наши (PG13/PG14, USART1
  PA9/PA10, PA0);
- CMSIS/`stm32f429xx.h` из `step-5-cmsis` — читаем для понимания, в проектах не
  используем;
- Ethernet/Mongoose (`step-7-webserver`) — на нашей плате нет Ethernet; вместо
  этого свои темы: SDRAM, LCD, гироскоп, тач, USB;
- Ozone — закрытый, требует перепрошивки ST-LINK в J-Link; используем
  OpenOCD + GDB;
- флаги сборки гайда (hard-float, `-Os`) — у нас пока soft-float и `-Og` (AGENTS.md §3.7).

## 4. План наших проектов

### 4.1. Обзор

| № | Папка | Тема | Из гайда | Железо платы | Документы |
|---|---|---|---|---|---|
| 01 | `problems/01_blink` | Минимальная прошивка + мигание LD3/LD4 | `step-0-minimal` + `step-1-blinky` | PG13, PG14 | RM0090 гл. 2, 6, 8, Table 63; UM1670 §7.5/Table 7 |
| 02 | `problems/02_systick` | SysTick: точные миллисекунды, неблокирующий таймер | `step-2-systick` | SysTick ядра | PM0214 (SysTick), RM0090 гл. 6, Table 63 |
| 03 | `problems/03_uart` | USART1 + VCP: вывод строк, приём | `step-3-uart` | PA9/PA10, ST-LINK VCP | RM0090 гл. 30, 6, 8; DS9405 Table 12; UM1670 §7.3.3 |
| 04 | `problems/04_printf` | `printf` через newlib, syscalls, порядок в коде | `step-4-printf` | USART1 | newlib, линкер; общий код → `common/` |
| 05 | `problems/05_debug` | Отладка: OpenOCD + GDB, точки останова, просмотр регистров | «Debug with Segger Ozone» (адаптировано) | ST-LINK SWD | UM1670 §7.3 |
| 06 | `problems/06_clock` | PLL 180 МГц, Flash latency, APB-прескулеры, `SystemInit`, пересчёт таймингов | `step-6-clock` | HSE 8 МГц (X3) | RM0090 гл. 6, 3; DS9405 |
| 07+ | см. §4.3 | Периферия платы: кнопка/EXTI, таймеры, SPI-гироскоп, I2C-тач, SDRAM, LCD, DMA… | — (нет в гайде, кроме weak-алиасов) | см. §4.3 | RM0090/UM1670 |

### 4.2. Детально по первым проектам

#### 01_blink — минимальная прошивка и мигание

> **Статус:** ✅ выполнено и проверено на плате (2026-12-27, см. `problems/01_blink/README.md`).

- **Цель:** собрать, прошить и увидеть, как LD3 (зелёный, PG13) и LD4 (красный,
  PG14) поочерёдно мигают с задержкой на пустых циклах. Это «Hello world» bare-metal
  и проверка всей цепочки сборка → прошивка.
- **Теория:** карта памяти и адреса Flash/SRAM (RM0090 гл. 2); RCC для F42x/43x —
  гл. 6, регистр `RCC_AHB1ENR`, бит GPIOGEN (бит 6); GPIO — гл. 8: `MODER`
  (2 бита на пин), `OTYPER`, `OSPEEDR`, `PUPDR`, `BSRR` (биты 0–15 — set, 16–31 —
  reset); векторная таблица STM32F42x/43x — RM0090 Table 63; пины LED — UM1670
  Table 7 и §7.5.
- **Из гайда:** `step-0-minimal` (векторная таблица, `link.ld`, `_reset`, `.data/.bss`,
  Makefile) + `step-1-blinky` (структуры `rcc`/`gpio`, `MODER`, `BSRR`, `spin`).
- **Адаптация:** банк GPIOG, включение тактирования `RCC->AHB1ENR` с битом 6;
  `MODER` — биты 26–27 для pin 13 и 28–29 для pin 14; вывод — `BSRR`. Заголовки
  свои (например, `rcc.h`, `gpio.h`), общий startup/линкер — в `common/`.
- **Проверка на железе:** `LD3` и `LD4` мигают по очереди; зафиксировать реальную
  полярность (активный уровень) в README.

#### 02_systick — точное время
- **Цель:** SysTick с прерыванием каждую 1 мс; мигание с периодом (например,
  250/500 мс) без «глухих» задержек; функция `timer_expired()`.
- **Теория:** SysTick ядра Cortex-M4 (PM0214): `CTRL`, `LOAD`, `VAL`, `CALIB` по
  `0xE000E010`; обработчик `SysTick_Handler` — слот 15 (RM0090 Table 63);
  `volatile` для переменной, меняющейся в прерывании; на старте МК работает от
  HSI 16 МГц → `LOAD = 16000 - 1`.
- **Из гайда:** `step-2-systick` (структура `systick`, `SysTick_Handler`,
  `volatile uint32_t s_ticks`, `timer_expired`).
- **Адаптация:** те же регистры; вывод LED — через наши функции из 01.
- **Проверка:** период мигания стабилен; в README — замер/визуальная оценка.

#### 03_uart — отладочный вывод через VCP
- **Цель:** инициализировать USART1 на 115200 8N1, выводить строку (например,
  «hi»/состояние LED) в терминал на ПК через ST-LINK VCP; принимать байты.
- **Теория:** USART — RM0090 гл. 30: `SR`, `DR`, `BRR`, `CR1` (`UE`, `RE`, `TE`),
  `CR2`, `CR3`; тактирование — RCC гл. 6: `APB2ENR`, бит USART1EN (бит 4);
  GPIO — AF-режим и `AFR` (гл. 8); распиновка: PA9 (TX), PA10 (RX), AF7 —
  DS9405 Table 12; VCP на USART1 — UM1670 §7.3.3.
- **Из гайда:** `step-3-uart` (структура `uart`, `gpio_set_af`, `BRR = FREQ/baud`,
  опрос `TXE`/`RXNE`).
- **Адаптация:** USART3 (PD8/PD9, APB1) → **USART1 (PA9/PA10, APB2)**, AF7;
  частота шины APB2 = 16 МГц (до PLL).
- **Проверка:** `cu -l /dev/cu.usbmodemXXXX -s 115200` (или другой терминал)
  показывает строки; по желанию — эхо принятых байт.

#### 04_printf — перенаправление printf и структура кода
- **Цель:** заменить `uart_write_buf()` на `printf()` (диагностика «printf-отладкой»);
  вынести общий код в `common/` (`startup.c`, `link.ld`, заголовки МК, `syscalls.c`).
- **Теория:** newlib и syscalls: `printf` → `_write`; заглушки `_sbrk`, `_fstat`,
  `_close`, `_isatty`, `_read`, `_lseek`; флаги `-nostartfiles -nostdlib --specs nano.specs -lc -lgcc`.
- **Из гайда:** `step-4-printf` (`_write`, `syscalls.c`, `hal.h` → у нас разбиение
  на модули `gpio`, `uart`, `rcc`…).
- **Проверка:** в терминале видны форматированные строки (номер тика, состояние LED).

#### 05_debug — отладка GDB + OpenOCD
- **Цель:** научиться отлаживать прошивку: загрузка `.elf`, точки останова,
  пошаговое выполнение, чтение памяти и регистров периферии, сброс.
- **Теория:** SWD (UM1670 §7.3), OpenOCD (интерфейс ST-LINK, target stm32f4x),
  GDB (`break`, `next`, `step`, `x`, `info registers`, `monitor reset halt`).
- **Из гайда:** раздел «Debug with Segger Ozone» — та же идея, но мы берём
  открытые OpenOCD + GDB (Ozone требует J-Link-прошивки ST-LINK).
- **Проверка:** остановка на `main`, шаг по `Gpio*`/`Rcc*`, просмотр `RCC->AHB1ENR`
  и `GPIOG->MODER`; в README — команды запуска.

#### 06_clock — 180 МГц от PLL
- **Цель:** перевести МК на максимальные 180 МГц, настроить Flash latency и
  кэши, прескулеры шин; пересчитать SysTick и UART под новые частоты.
- **Теория:** RM0090 гл. 6 — RCC: `CR` (HSEON/HSERDY, PLLON/PLLRDY), `PLLCFGR`
  (PLLM, PLLN, PLLP, PLLQ, источник), `CFGR` (SW/SWS, HPRE, PPRE1, PPRE2);
  ограничения: вход VCO 1–2 МГц, VCO 100–432 МГц, SYSCLK ≤ 180 МГц,
  APB1 ≤ 45 МГц, APB2 ≤ 90 МГц; гл. 3 — `FLASH_ACR`: latency (5 WS для 180 МГц),
  prefetch/caches.
- **Из гайда:** `step-6-clock` (HSI 16 → PLLM 8, PLLN 180, PLLP 2 → 180 МГц;
  `SystemInit()` в `sysinit.c`, вызывается из стартапа).
- **Адаптация:** источник — HSE 8 МГц (кварц X3; проверить на плате) или HSI 16 МГц;
  для HSE 8 МГц возможен PLLM 4, PLLN 180, PLLP 2 (VCO 360 МГц → SYSCLK 180 МГц);
  APB1 /4 = 45 МГц, APB2 /2 = 90 МГц; `BRR` USART1 считается от 90 МГц;
  SysTick — от 180 МГц. PLLQ (USB 48 МГц) решим отдельно при необходимости.
- **Проверка:** мигание сохраняет периоды, UART работает на 115200 (значит,
  `BRR` пересчитан верно).

### 4.3. Кандидаты на следующие проекты (периферия платы)

> Порядок и детали уточним по мере прохождения; часть даташитов придётся найти
> отдельно (их нет в `stm32/`).

- **Кнопка B1 (PA0) и EXTI:** вход с подтяжкой, антидребезг по SysTick, внешнее
  прерывание EXTI0, NVIC (нужен `core_cm4.h`?). RM0090 гл. 8, 9 (SYSCFG), 12 (EXTI),
  Table 63; UM1670 §7.6.
- **Таймеры и PWM:** TIM2–TIM5, TIM6/7, TIM1/8 (RM0090 гл. 18, 20, 17); выводы
  через P1/P2 (UM1670 Table 7); например, плавное мигание внешнего светодиода.
- **SPI5 + гироскоп I3G4250D:** PF7 (SCK), PF8 (MISO), PF9 (MOSI), PC1 (CS);
  RM0090 гл. 28 (SPI), гл. 8 (AF); UM1670 §7.8; нужен даташит I3G4250D (WHO_AM_I,
  регистры угловой скорости).
- **I2C + тач-панель SX8651:** RM0090 гл. 27 (I2C), гл. 8; UM1670 (пины уточнить
  по UM1670/схеме); нужен даташит SX8651.
- **FMC + SDRAM IS42S16400J (8 МБ):** RM0090 гл. 37 (FMC), UM1670 §7.10; init-последовательность
  SDRAM, тест памяти.
- **LTDC + LCD 2.4″ (ILI9341):** RM0090 гл. 16 (LTDC), UM1670 §7.9; framebuffer
  в SDRAM (240×320×2 = 150 КБ, в основной SRAM не помещается целиком).
- **DMA + USART:** RM0090 гл. 10, 30; фоновый приём/передача.
- **USB OTG FS:** RM0090 гл. 34, UM1670 §7.7.
- **ADC/DAC, IWDG/WWDG, RTC, режимы сна:** RM0090 гл. 13, 14, 21, 22, 26, 5.
- **Закрепление из шаблонов гайда (`templates/cli`):** UART CLI — команды
  `led on/off`, hexdump RAM, `help`.

## 5. Формат проекта и README

Каждый проект — в `problems/NN_тема/` (см. `AGENTS.md` §5):

```
problems/NN_тема/
  Makefile
  src/           — исходники приложения
  inc/           — заголовки проекта
  README.md      — цель, теория, проверка на железе, выводы
```

- Общий код (startup, линкер-скрипт, заголовки регистров, утилиты) — в `common/`,
  подключается из проектов; не копируется.
- Шаблон README:
  1. **Цель** — что делаем и зачем.
  2. **Что изучаем** — разделы RM0090 / DS9405 / UM1670 / PM0214.
  3. **Аппаратная часть** — пины, перемычки, оговорки платы.
  4. **Ход работы / заметки** — регистры, формулы, схемы.
  5. **Проверка на железе** — что реально увидели.
  6. **Вопросы и выводы** — что осталось непонятно, что проверить.

## 6. Чек-лист перед стартом проекта

1. Прочитать нужные разделы RM/DS/UM и выписать регистры, биты, адреса.
2. Сверить пины: UM1670 Table 7 + DS9405 Table 12 (AF).
3. Решить, что из кода идёт в `common/`, а что — в проект.
4. Сформулировать, что именно проверяем на плате (наблюдаемый результат).
5. Собрать → прошить → проверить → записать в README.
6. Отметить прогресс в §7 этого файла.

## 7. Журнал прохождения

| Проект | Статус | Заметки |
|---|---|---|
| 01_blink | в подготовке | тулчейн установлен (2026-12-21), созданы заготовки и `TASK.md` |
| 02_systick | не начат | |
| 03_uart | не начат | |
| 04_printf | не начат | |
| 05_debug | не начат | |
| 06_clock | не начат | |
| 07+ | не начаты | уточнить по мере прохождения |
