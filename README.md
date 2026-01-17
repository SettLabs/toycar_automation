# toycar_automation
Side project to test the drawio functionality in meles.

## Contains

- **design_files** Diptrace schematic and layout file
- **firmware** CMake project containing the code running on the STM32U083
- **meles_config** Files used by meles.

## Status

- Controlling the leds on the carrier works.
- Controlling the car movement via UART to STM32 works (speed & direction control).

## Next

- ToF sensor integration for avoidance, auto speed adjustment.
- Light sensor to run away from light or stop in the dark
- ...
