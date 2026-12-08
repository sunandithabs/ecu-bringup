# ecu-bringup

STM32L496ZG firmware for the GUI Firmware Design Test. Built with STM32CubeMX (CMake) and arm-none-eabi-gcc. CI builds it on every push. Not yet run on hardware.

## Behavior

- OLED (SSD1306, I2C1) scrolls "Hello" each second and inverts colors on the same tick. Button PC13 toggles "Hello" and "Welcome" through a state machine.
- USART2 and USART1 receive with DMA and idle-line interrupts. USART2 text goes to the OLED, USART1 data goes into a struct, as does the ADC1 DMA result.
- ADC value plus 1 V (1241 counts, clamped at 4095) goes to DAC1 through circular DMA, triggered by TIM2.
- Input PB0: high sends the ADC value as hex over I2C2 (0x7C, 100 kHz), low sends it over SPI1 (1.875 MHz). Both use interrupts at top priority.
- IWDG timeout is 2 s. `F` on USART2 stops the refresh and forces a reset.
- `#<ms>` on USART2 (1 to 100) sets the TIM7 period. Each tick sends the ADC value on USART2 as hex.

## Notes

- Clock: HSI through the PLL to 60 MHz.
- `FEAT_1` to `FEAT_8` in `Core/Inc/main_user_code.h` compile out functions 1 to 8.

## AI assistance

Claude (Anthropic) was used to draft the application code (`main_user_code.h`), the SSD1306 driver, and to review the peripheral configuration.

## Build

    cmake --preset Debug && cmake --build --preset Debug

## Pinout

![pinout](docs/pinout.png)
