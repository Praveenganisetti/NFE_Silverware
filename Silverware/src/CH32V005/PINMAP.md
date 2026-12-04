# CH32V005 Pin Map (`CH32V005_test_board`)

Board: **CH32V005F6P6 (TSSOP20)**. The pin functions below are also valid for the
**CH32V005F6U6 (QFN20)** on the same GPIOs; only the physical pin numbers differ.
Motor drive: **4x brushed PWM at 32 kHz** (TIM1 CH1-CH4).

## Function to pin assignment

| Function | GPIO | TSSOP20 pin | Peripheral / AF | Notes |
|---|---|---|---|---|
| Motor 1 (back-left) | PD2 | 19 | TIM1_CH1 | default AF, no remap |
| Motor 2 (front-left) | PA1 | 5 | TIM1_CH2 | default AF, no remap |
| Motor 3 (back-right) | PC3 | 13 | TIM1_CH3 | default AF, no remap |
| Motor 4 (front-right) | PC4 | 14 | TIM1_CH4 | default AF, no remap |
| Gyro SCL | PC2 | 12 | I2C_SCL | hardware-I2C default |
| Gyro SDA | PC1 | 11 | I2C_SDA | hardware-I2C default; also SPI_NSS default |
| Radio CLK | PC5 | 15 | soft-SPI SCK | hardware SPI_SCK default |
| Radio DATA | PC6 | 16 | soft-SPI MOSI/DATA | hardware SPI_MOSI default |
| Radio CS | PC7 | 17 | GPIO (software CS) | hardware SPI_MISO default |
| Battery ADC | PA2 | 6 | ADC_IN0 | 10k/10k divider assumed |
| LED1 | PD0 | 8 | GPIO | active-high assumed |
| LED2 | PC0 | 10 | GPIO | active-high assumed |
| SWIO (debug) | PD1 | 18 | SWIO/SWDIO | **reserved** |
| NRST | PD7 / PA4 | 4 | reset | **reserved**; PA4 is shorted to PD7 |
| Spare | PD3 | 20 | GPIO | e.g. SPI MISO / CS / IRQ |
| Spare | PD4 | 1 | GPIO | e.g. FPV |
| Spare | PD5 | 2 | GPIO | e.g. buzzer / USART1_TX |
| Spare | PD6 | 3 | GPIO | e.g. USART1_RX |

VDD = pin 9, VSS = pin 7 on TSSOP20.

## Bus overlap: I2C and SPI are active simultaneously

The IMU runs on I2C while the radio runs on SPI, so **both buses are live at the
same time**. The two pin groups must never overlap:

- I2C group: `PC1` (SDA), `PC2` (SCL)
- SPI group: `PC5` (SCK), `PC6` (DATA/MOSI), `PC7` (CS)

Known overlap hazards on the CH32V005:

1. **PC1 is the silicon default for both `I2C_SDA` and `SPI_NSS`.**
   Do not enable hardware SPI NSS on PC1 while I2C is in use. The radio CS is
   therefore a software GPIO on PC7, not PC1.
2. **I2C partial-remap-2 moves SDA/SCL onto PC6/PC5**, which would collide with
   the SPI bus. Do not select that remap while SPI is active.
3. **On the QSOP24 package (CH32V005E6R6), PC5 is the reset pin**, so PC5 cannot
   be used for SPI SCK on that package.
4. `PD1` is the SWIO debug pin and is reserved; it also has I2C remap options,
   so keep it out of both buses.
5. `PA4` and `PD7` are internally shorted (D6/F6 packages); do not drive PA4.

If the devices are ever swapped (RF on I2C, IMU on SPI), keep the groups
disjoint: leave I2C on `PC1/PC2`, keep SPI on `PC5/PC6/PC7`, and move CS/MISO to
a spare (`PD3`-`PD6`). As long as the sets `{PC1,PC2}` and `{PC5,PC6,PC7}` stay
separate, both peripherals can run concurrently.

## Where this is configured

- Pin/function defines: `Silverware/src/targets.h`, `#ifdef CH32V005_test_board`.
- Soft-I2C pin selects and PWM enables: `Silverware/src/hardware.h`.
- Drivers (to be added): `Silverware/src/CH32V005/`.

## Package notes

- **QFN12 (CH32V005D6U6):** not enough usable I/O for 4 motors + gyro + 3-wire
  radio + ADC. Not supported by this map.
- **TSSOP20 / QFN20:** supported (table above).
- **QSOP24 (CH32V005E6R6):** has extra pins, but PC5 is reset and PA1/PA6 are
  internally shorted; reassess before using it.

## Assumptions to verify against the real board

- Battery divider: 10k / 10k, ADC reference 3.3 V.
- LEDs wired active-high (add `LED1_INVERT` / `LED2_INVERT` if active-low).
- Gyro mounting rotation not yet set (`SENSOR_ROTATE_*`).
- Internal HSI x2 = 48 MHz, so no crystal is required and PA1/PA2 stay usable.
