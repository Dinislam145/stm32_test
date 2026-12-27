#include "rcc.hpp"
#include "led.hpp"

int main(){
    
    /* Включаем тактирование порта G (RM0090 §6.3.10, с. 182: бит GPIOGEN). */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOGEN;

    /* Настраиваем ножки PG13 и PG14 в режим выхода (RM0090 §8.4.1, с. 283). */
    LED_PORT->MODER &= ~((3U << (LED3_PIN * 2U)) | (3U << (LED4_PIN * 2U))); /* Сначала обнуляем 2 бита MODER[y] для каждой ножки. */
    LED_PORT->MODER |= ((1U << (LED3_PIN * 2U)) | (1U << (LED4_PIN * 2U))); /* Потом устанавливаем 01 — режим выхода для каждой ножки. */

    while (true) {
        LedSet(LED3_PIN, LedLevel::On);
        LedSet(LED4_PIN, LedLevel::Off);
        for (volatile uint32_t i = 0; i < 4000000; i += 1) { } /* Задержка ~0.5 с при частоте SYSCLK = 168 МГц. */

        LedSet(LED3_PIN, LedLevel::Off);
        LedSet(LED4_PIN, LedLevel::On);
        for (volatile uint32_t i = 0; i < 4000000; i += 1) { } /* Задержка ~0.5 с при частоте SYSCLK = 168 МГц. */

        LedSet(LED3_PIN, LedLevel::On);
        LedSet(LED4_PIN, LedLevel::On);
        for (volatile  uint32_t i = 0; i < 4 * 1000000; i += 1) { } /* Задержка ~0.5 с при частоте SYSCLK = 168 МГц. */

        LedSet(LED3_PIN, LedLevel::Off);
        LedSet(LED4_PIN, LedLevel::Off);
        for (volatile uint32_t i = 0; i < 4 * 1000000; i += 1) { } /* Задержка ~0.5 с при частоте SYSCLK = 168 МГц. */
    }
}