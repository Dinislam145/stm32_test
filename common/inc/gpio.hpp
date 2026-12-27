/**
 * \file gpio.hpp
 * \brief Регистры GPIO (General-Purpose I/O) STM32F429ZIT6.
 *
 * Источник: RM0090 (dm00031020.pdf):
 *   - базы портов GPIOA..GPIOK (шаг 0x400, шина AHB1): гл. 2, Table 1, с. 65;
 *   - карта регистров порта: гл. 8, §8.4.11, Table 40, с. 289–290;
 *   - режимы MODER: гл. 8, §8.4.1, с. 283;
 *   - BSRR: гл. 8, §8.4.7;
 *   - AFR: гл. 8, §8.4.9–8.4.10.
 *
 * Каждый порт (A..K) — это 16 ножек и один блок регистров на всех:
 *   MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2].
 * После сброса тактирование GPIO выключено (RM0090 §2.1.11, с. 64):
 * сначала RCC->AHB1ENR |= (1 << GPIOxEN), потом работа с регистрами порта.
 */

#pragma once

#include "stm32f429zi.hpp"

/* Базы портов GPIOA..GPIOK на шине AHB1 (RM0090, гл. 2, Table 1, с. 65):
 * GPIOA = 0x4002_0000, шаг между портами 0x400. */
#define GPIOA_BASE (AHB1PERIPH_BASE + 0x0000U)
#define GPIOB_BASE (AHB1PERIPH_BASE + 0x0400U)
#define GPIOC_BASE (AHB1PERIPH_BASE + 0x0800U)
#define GPIOD_BASE (AHB1PERIPH_BASE + 0x0C00U)
#define GPIOE_BASE (AHB1PERIPH_BASE + 0x1000U)
#define GPIOF_BASE (AHB1PERIPH_BASE + 0x1400U)
#define GPIOG_BASE (AHB1PERIPH_BASE + 0x1800U)
#define GPIOH_BASE (AHB1PERIPH_BASE + 0x1C00U)
#define GPIOI_BASE (AHB1PERIPH_BASE + 0x2000U)
#define GPIOJ_BASE (AHB1PERIPH_BASE + 0x2400U)
#define GPIOK_BASE (AHB1PERIPH_BASE + 0x2800U)

/**
 * \brief Режимы ножки (поле MODER[y], 2 бита на ножку, RM0090 §8.4.1, с. 283).
 *
 * 00 — вход, 01 — выход, 10 — альтернативная функция (AF), 11 — аналог.
 */
enum class GpioMode : uint32_t {
	Input = 0U,	/**< 00: вход */
	Output = 1U,	/**< 01: обычный выход */
	AltFunction = 2U,	/**< 10: альтернативная функция (периферия) */
	Analog = 3U,	/**< 11: аналоговый режим (АЦП/ЦАП) */
};

/**
 * \brief Карта регистров одного порта GPIO (RM0090, §8.4.11, Table 40, с. 289–290).
 *
 * Смещения от базы порта:
 *   0x00 MODER   — режим ножек: 2 бита на ножку (00 вход, 01 выход, 10 AF, 11 аналог)
 *   0x04 OTYPER  — тип выхода: 0 push-pull, 1 open-drain (1 бит на ножку)
 *   0x08 OSPEEDR — скорость переключения: 2 бита на ножку
 *   0x0C PUPDR   — подтяжка: 00 нет, 01 вверх, 10 вниз (2 бита на ножку)
 *   0x10 IDR     — входные данные (читаем уровни на ножках)
 *   0x14 ODR     — выходные данные (уровни на выходах)
 *   0x18 BSRR    — атомарная установка/сброс: старшие 16 бит — сброс (BR),
 *                  младшие 16 бит — установка (BS)
 *   0x1C LCKR    — блокировка конфигурации ножек
 *   0x20 AFR[0]  — AFRL: альтернативные функции ножек 0..7 (4 бита на ножку)
 *   0x24 AFR[1]  — AFRH: альтернативные функции ножек 8..15 (4 бита на ножку)
 *
 * Все поля `volatile`: значения меняет железо, компилятор не должен
 * кэшировать их в регистрах CPU.
 */
struct Gpio {
	volatile uint32_t MODER;	/**< 0x00 — режим ножек (RM0090 §8.4.1, с. 283) */
	volatile uint32_t OTYPER;	/**< 0x04 — тип выхода (RM0090 §8.4.2, с. 283) */
	volatile uint32_t OSPEEDR;	/**< 0x08 — скорость (RM0090 §8.4.3, с. 284) */
	volatile uint32_t PUPDR;	/**< 0x0C — подтяжка (RM0090 §8.4.4, с. 284–285) */
	volatile uint32_t IDR;		/**< 0x10 — входные данные (RM0090 §8.4.5) */
	volatile uint32_t ODR;		/**< 0x14 — выходные данные (RM0090 §8.4.6) */
	volatile uint32_t BSRR;		/**< 0x18 — set/reset (RM0090 §8.4.7) */
	volatile uint32_t LCKR;		/**< 0x1C — блокировка (RM0090 §8.4.8) */
	volatile uint32_t AFR[2];	/**< 0x20 — AFRL (ножки 0..7), 0x24 — AFRH (8..15) */
};

/* Указатели на порты: доступ вида GPIOG->MODER, GPIOC->BSRR и т.д. */
#define GPIOA ((Gpio *)GPIOA_BASE)
#define GPIOB ((Gpio *)GPIOB_BASE)
#define GPIOC ((Gpio *)GPIOC_BASE)
#define GPIOD ((Gpio *)GPIOD_BASE)
#define GPIOE ((Gpio *)GPIOE_BASE)
#define GPIOF ((Gpio *)GPIOF_BASE)
#define GPIOG ((Gpio *)GPIOG_BASE)
#define GPIOH ((Gpio *)GPIOH_BASE)
#define GPIOI ((Gpio *)GPIOI_BASE)
#define GPIOJ ((Gpio *)GPIOJ_BASE)
#define GPIOK ((Gpio *)GPIOK_BASE)

/* Проверка смещений структуры при компиляции (сверка с RM0090, Table 40):
 * если структура разъедется с картой регистров, сборка упадёт здесь. */
static_assert(__builtin_offsetof(Gpio, MODER) == 0x00U, "GPIO->MODER должен быть по смещению 0x00");
static_assert(__builtin_offsetof(Gpio, IDR) == 0x10U, "GPIO->IDR должен быть по смещению 0x10");
static_assert(__builtin_offsetof(Gpio, BSRR) == 0x18U, "GPIO->BSRR должен быть по смещению 0x18");
static_assert(__builtin_offsetof(Gpio, AFR) == 0x20U, "GPIO->AFR должен быть по смещению 0x20");
static_assert(sizeof(Gpio) == 0x28U, "размер блока GPIO должен быть 0x28 байт");
