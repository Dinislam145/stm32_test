/**
 * \file led.hpp
 * \brief Пользовательские светодиоды платы STM32F429I-DISC1 (LD3 и LD4).
 *
 * Источник: UM1670 (um1670-discovery-kit-with-stm32f429zi-mcu-stmicroelectronics.pdf):
 *   - §7.5 «LEDs», с. 20: LD3 (зелёный) — PG13, LD4 (красный) — PG14;
 *   - Table 7 «STM32 pin description versus board functions», с. 29–30.
 *
 * Обе ножки принадлежат порту G, поэтому тактирование GPIOG нужно включить
 * до настройки ножек (RM0090 §2.1.11, с. 64; §6.3.10, с. 182 — бит GPIOGEN).
 */

#pragma once

#include "gpio.hpp"

/* Порт и ножки светодиодов (UM1670, Table 7). */
#define LED_PORT GPIOG	/**< порт G (RM0090, Table 1, с. 65: 0x4002_1800) */
#define LED3_PIN (13U)	/**< LD3, зелёный — PG13 */
#define LED4_PIN (14U)	/**< LD4, красный — PG14 */

/**
 * \brief Уровень на ножке для состояния светодиода.
 *
 * На плате MB1075 светодиоды включены между +3.3 В и ножкой МК (анод к VDD,
 * катод к GPIO), поэтому:
 *   0 на ножке — ток течёт, светодиод горит;
 *   1 на ножке — ток не течёт, светодиод погашен.
 * Полярность проверить на реальной плате (AGENTS.md §2.3) и записать в README.
 */
enum class LedLevel : uint32_t {
	Off = 0U,	/**< высокий уровень — светодиод погашен */
	On = 1U,	/**< низкий уровень — светодиод горит */
};

/**
 * \brief Включить или погасить светодиод на заданной ножке порта G.
 *
 * Использует BSRR (RM0090, §8.4.7): младшие 16 бит — установка ножки (set),
 * старшие 16 бит — сброс (reset). Запись одной операцией — без read-modify-write.
 *
 * \param pin   Номер ножки порта G (LED3_PIN или LED4_PIN).
 * \param level LedLevel::On или LedLevel::Off.
 */
inline void LedSet(const uint32_t pin, const LedLevel level) noexcept
{
	if (level == LedLevel::On) {
		/* Светодиод горит при 0 → сбрасываем ножку: бит в старших 16 битах BSRR. */
		LED_PORT->BSRR = 1U << (pin + 16U);
	} else {
		/* Светодиод погашен при 1 → устанавливаем ножку: бит в младших 16 битах BSRR. */
		LED_PORT->BSRR = 1U << (pin + 0U);
	}
}
