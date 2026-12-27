# docs/img — схемы из документации (отрендеренные страницы PDF)

Нужны для быстрого просмотра; оригиналы — в `stm32/`.

| Файл | Источник |
|---|---|
| `mcu_block_diagram.png` | DS9405 (datasheet STM32F427xx/429xx), Figure 4, с. 20 — блок-диаграмма МК |
| `mcu_system_architecture.png` | RM0090, Figure 2, с. 62 — системная архитектура STM32F42x/43x (шины, DMA, память) |
| `memory_map.png` | RM0090, Table 3/4, с. 71–72 — карта памяти (адреса регионов) |
| `board_block_diagram.png` | UM1670, Figure 2, с. 12 — блок-диаграмма платы STM32F429I-DISC1 |
| `board_top_layout.png` | UM1670, Figure 3, с. 13 — расположение элементов на плате (вид сверху) |
| `board_connections.png` | UM1670, Figure 7, с. 18 — соединения платы (STM32 ↔ ST-LINK ↔ LCD и USB) |

Электрическая принципиальная схема платы (MB1075) в `stm32/` отсутствует — её
нужно скачать отдельно со страницы продукта ST (32F429IDISCOVERY → Documentation →
CAD Resources / Board schematics).
