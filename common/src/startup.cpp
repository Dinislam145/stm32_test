/**
 * \file startup.cpp
 * \brief Стартовая обвязка STM32F429ZIT6: векторная таблица и Reset-обработчик.
 *
 * При сбросе ядро Cortex-M4 читает из начала Flash (0x0800_0000):
 *   - слово 0 — начальное значение SP (символ _estack из линкер-скрипта);
 *   - слово 1 — адрес обработчика Reset (_reset).
 * Далее по адресам идёт таблица векторов: 16 исключений ядра + 91 прерывание
 * периферии STM32F42x/43x (RM0090, гл. 12, Table 63, с. 377–381).
 */

#include <cstdint>

extern "C"
{
	/** \brief Адрес точки входа; определён в stm32f429zi.ld как вершина SRAM. */
	void _estack(void);

	/** \brief Reset-обработчик; определён ниже. */
	void _reset(void);

	/** \brief Границы .bss в SRAM (символы линкер-скрипта). */
	extern uint32_t _sbss;
	extern uint32_t _ebss;

	/** \brief Границы .data в SRAM и её копия во Flash (символы линкер-скрипта). */
	extern uint32_t _sdata;
	extern uint32_t _edata;
	extern uint32_t _sidata;

	/** \brief Тип элемента таблицы векторов: указатель на обработчик без аргументов. */
	using VectorHandler = void (*)(void);

	/**
	 * \brief Векторная таблица STM32F42x/43x в начале Flash (RM0090, Table 63).
	 *
	 * Индексы: [0] — SP, [1] — Reset, [2] — NMI, [3] — HardFault, ...
	 * [15] — SysTick, [16..] — 91 прерывание периферии.
	 * Остальные записи нулевые — обработчиков для них пока нет.
	 */
	__attribute__((section(".vectors"), used))
	VectorHandler vectors[16 + 91] = {
		_estack,	/**< [0] начальное значение SP (вершина стека) */
		_reset,		/**< [1] Reset-обработчик */
	};
}

/** \brief Точка входа пользовательской программы (объявлена для вызова из ResetHandler). */
int main(void);

/**
 * \brief Инициализация памяти и вызов main().
 *
 * Обычная C++-функция (не naked): компилятору разрешено использовать стек
 * (SP уже загружен ядром из первого слова таблицы векторов) и стандартный
 * пролог/эпилог. Вызывается из asm-заглушки _reset().
 *
 * Шаги:
 *   1) обнулить .bss  (_sbss.._ebss);
 *   2) скопировать .data из Flash (_sidata) в SRAM (_sdata.._edata);
 *   3) вызвать main();
 *   4) остановиться в бесконечном цикле, если main() вернётся.
 */
extern "C" [[noreturn]] void ResetHandler(void)
{
	for (uint32_t *dst = &_sbss; dst < &_ebss; dst++) {
		*dst = 0;
	}

	for (uint32_t *dst = &_sdata, *src = &_sidata; dst < &_edata;) {
		*dst++ = *src++;
	}

	main();

	while (1) {
	}
}

/**
 * \brief Reset-обработчик: минимальная asm-заглушка, передающая управление ResetHandler().
 *
 * `naked` — компилятор не генерирует пролог/эпилог. По документации GCC
 * (Common Function Attributes, `naked`) внутри naked-функции безопасно
 * использовать только basic asm; смешивать с C/C++-кодом не рекомендуется.
 * Поэтому вся логика вынесена в обычную функцию ResetHandler().
 */
extern "C" __attribute__((naked, noreturn)) void _reset(void)
{ 
	__asm volatile("bl ResetHandler");
}
