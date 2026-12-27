/**
 * \file rcc.hpp
 * \brief Регистры RCC (Reset and Clock Control) STM32F42x/43x.
 *
 * Источник: RM0090 (dm00031020.pdf), гл. 6 «Reset and clock control for
 * STM32F42xxx and STM32F43xxx (RCC)»:
 *   - база RCC 0x4002_3800: гл. 2, Table 1, с. 65;
 *   - карта регистров: §6.3.26, Table 34, с. 211–213;
 *   - биты RCC_AHB1ENR: §6.3.10, с. 181–182.
 *
 * После сброса тактирование всей периферии выключено (RM0090 §2.1.11, с. 64):
 * прежде чем обращаться к регистрам блока (GPIO, USART, ...), нужно включить
 * его часы в одном из регистров RCC_*ENR.
 */

#pragma once

#include "stm32f429zi.hpp"

/* Базовый адрес блока RCC на шине AHB1 (RM0090, гл. 2, Table 1, с. 65):
 * 0x4002_3800 = AHB1PERIPH_BASE (0x4002_0000) + 0x3800. */
#define RCC_BASE (AHB1PERIPH_BASE + 0x3800U)

/**
 * \brief Карта регистров RCC (RM0090, гл. 6, §6.3.26, Table 34, с. 211–213).
 *
 * Поля идут строго по порядку смещений: каждое поле — 32-битный регистр,
 * пропуски (reserved в RM0090) тоже объявлены полями, иначе следующие
 * регистры съедут со своих адресов.
 * Все поля `volatile`: значения меняет железо, компилятор не должен
 * кэшировать их в регистрах CPU.
 */
struct Rcc {
	volatile uint32_t CR;           /* 0x00 — управление тактированием (HSI/HSE/PLL) */
	volatile uint32_t PLLCFGR;      /* 0x04 — конфигурация PLL */
	volatile uint32_t CFGR;         /* 0x08 — выбор SYSCLK, делители шин */
	volatile uint32_t CIR;          /* 0x0C — флаги и прерывания тактирования */
	volatile uint32_t AHB1RSTR;     /* 0x10 — сброс периферии AHB1 */
	volatile uint32_t AHB2RSTR;     /* 0x14 — сброс периферии AHB2 */
	volatile uint32_t AHB3RSTR;     /* 0x18 — сброс периферии AHB3 */
	volatile uint32_t reserved_1c;  /* 0x1C — reserved (RM0090, Table 34) */
	volatile uint32_t APB1RSTR;     /* 0x20 — сброс периферии APB1 */
	volatile uint32_t APB2RSTR;     /* 0x24 — сброс периферии APB2 */
	volatile uint32_t reserved_28;  /* 0x28 — reserved */
	volatile uint32_t reserved_2c;  /* 0x2C — reserved */
	volatile uint32_t AHB1ENR;      /* 0x30 — включение тактирования AHB1 (GPIOA..GPIOK) */
	volatile uint32_t AHB2ENR;      /* 0x34 — включение тактирования AHB2 */
	volatile uint32_t AHB3ENR;      /* 0x38 — включение тактирования AHB3 */
	volatile uint32_t reserved_3c;  /* 0x3C — reserved */
	volatile uint32_t APB1ENR;      /* 0x40 — включение тактирования APB1 */
	volatile uint32_t APB2ENR;      /* 0x44 — включение тактирования APB2 */
	volatile uint32_t reserved_48;  /* 0x48 — reserved */
	volatile uint32_t reserved_4c;  /* 0x4C — reserved */
	volatile uint32_t AHB1LPENR;    /* 0x50 — AHB1 в режимах пониженного энергопотребления */
	volatile uint32_t AHB2LPENR;    /* 0x54 — AHB2 low-power enable */
	volatile uint32_t AHB3LPENR;    /* 0x58 — AHB3 low-power enable */
	volatile uint32_t reserved_5c;  /* 0x5C — reserved */
	volatile uint32_t APB1LPENR;    /* 0x60 — APB1 low-power enable */
	volatile uint32_t APB2LPENR;    /* 0x64 — APB2 low-power enable */
	volatile uint32_t reserved_68;  /* 0x68 — reserved */
	volatile uint32_t reserved_6c;  /* 0x6C — reserved */
	volatile uint32_t BDCR;         /* 0x70 — управление доменом backup (LSE, RTC) */
	volatile uint32_t CSR;          /* 0x74 — управление и статус (LSI, сбросы) */
	volatile uint32_t reserved_78;  /* 0x78 — reserved */
	volatile uint32_t reserved_7c;  /* 0x7C — reserved */
	volatile uint32_t SSCGR;        /* 0x80 — генератор модуляции тактирования */
	volatile uint32_t PLLI2SCFGR;   /* 0x84 — конфигурация PLLI2S */
	volatile uint32_t PLLSAICFGR;   /* 0x88 — конфигурация PLLSAI */
	volatile uint32_t DCKCFGR;      /* 0x8C — выбор тактирования для периферии */
};

/* Указатель на регистровый блок RCC: доступ вида RCC->AHB1ENR. */
#define RCC ((Rcc *)RCC_BASE)

/* Бит GPIOGEN в RCC_AHB1ENR (RM0090, гл. 6, §6.3.10, с. 182):
 * 1 — тактирование порта G включено, 0 — выключено (после сброса 0). */
#define RCC_AHB1ENR_GPIOGEN_Pos (6U)
#define RCC_AHB1ENR_GPIOGEN (1U << RCC_AHB1ENR_GPIOGEN_Pos)

/* Проверка смещений при компиляции (сверка с RM0090, Table 34, с. 211–213):
 * если структура разъедется с картой регистров, сборка упадёт здесь. */
static_assert(__builtin_offsetof(Rcc, AHB1ENR) == 0x30U, "RCC->AHB1ENR должен быть по смещению 0x30");
static_assert(__builtin_offsetof(Rcc, APB1ENR) == 0x40U, "RCC->APB1ENR должен быть по смещению 0x40");
static_assert(__builtin_offsetof(Rcc, APB2ENR) == 0x44U, "RCC->APB2ENR должен быть по смещению 0x44");
static_assert(__builtin_offsetof(Rcc, BDCR) == 0x70U, "RCC->BDCR должен быть по смещению 0x70");
static_assert(__builtin_offsetof(Rcc, DCKCFGR) == 0x8CU, "RCC->DCKCFGR должен быть по смещению 0x8C");
static_assert(sizeof(Rcc) == 0x90U, "размер блока RCC должен быть 0x90 байт");

