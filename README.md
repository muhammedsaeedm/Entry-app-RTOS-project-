# Entry App RTOS Project — 5-LED FreeRTOS Priority Demo (Nucleo-F401RE)

STM32CubeMX + FreeRTOS (CMSIS-RTOS v2) project for STM32 Nucleo-F401RE driving 5 external LEDs across 3 priority levels using `osDelayUntil()`.

## Demo Video
- [Watch Project Demo Video](https://drive.google.com/file/d/1kL69K2Eu25O6afAw4U-xttIwBGYh4eCP/view?usp=drivesdk)

## Tasks, Pins & Priorities

| Priority | Color | Task | LED | MCU Pin | Arduino Header Pin | Period | RTOS Priority |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| 1st (Highest) | Red | `task3` | `LED3` | `PB10` | `D6` | `1500 ms` | `osPriorityAboveNormal` (`32`) |
| 2nd | Green 1 | `task1` | `LED1` | `PB5` | `D4` | `500 ms` | `osPriorityNormal` (`24`) |
| 2nd | Green 2 | `task2` | `LED2` | `PB4` | `D5` | `1000 ms` | `osPriorityNormal` (`24`) |
| 3rd (Lowest) | Blue 1 | `task4` | `LED4` | `PA8` | `D7` | `2000 ms` | `osPriorityBelowNormal` (`16`) |
| 3rd (Lowest) | Blue 2 | `task5` | `LED5` | `PA9` | `D8` | `2500 ms` | `osPriorityBelowNormal` (`16`) |

## Build & Flash
- CubeMX project file: `F401_RTOS_LED_OLED.ioc`
```bash
make -j$(nproc)
make flash
```
