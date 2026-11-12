# Cliff sensing firmware

## Wiring from the current schematics

| Signal | MCU pin | Function |
|---|---|---|
| Left OUT | PA2 | ADC1 channel 2 |
| Right OUT | PA3 | ADC1 channel 3 |
| Left LED enable | PC0 | Active-high output |
| Right LED enable | PC1 | Active-high output |

Daughterboard connector: 1 = 3.3 V, 2 = ground, 3 = OUT, 4 = LED enable.
Phototransistor reflection pulls OUT down. Verify connector orientation before wiring.
PA2/PA3 are not available for the Nucleo default ST-Link UART in this configuration; USART2 remains PD5/PD6.

## Sampling and calibration

ADC1 uses 12-bit, PCLK/2 (8 MHz with the current 16 MHz system clock), longest sampling time, one channel per conversion, and bounded 2 ms waits. This module owns ADC1; future battery measurement must share this driver, not independently reinitialize it.

LEDs start off. Every sampling cycle measures both channels with LEDs off, then lights and measures each sensor separately. At least 5 ms settling time separates phases; no two LEDs are intentionally on together. Contrast = off ADC minus on ADC. One pair normally takes about 20 ms plus main-loop execution and peripheral delays.

Movement is blocked after every reset until explicit calibration. Calibration is not persisted and is never automatic.

1. Support the entire robot on the intended, level floor with the sensors in their final mounted positions. Do not calibrate over an edge or on a raised fixture.
2. While disarmed, send uppercase K. Acceptance means calibration started, not succeeded.
3. Keep it still, then send J. Require CAL=1, BUSY=0, VALID=1, DROP=0,0 and recent AGE.
4. X clears an existing latched fault only when all other safety sources, including ToF and bumpers, are clear. Then A can arm.

K replaces the previous baseline. It cannot tell whether the operator chose a safe reference surface. Recalibrate only on verified supported floor.

Both channels must pass 16 consecutive paired readings, contrast >=200 ADC counts, and max-minus-min <=20% of the minimum. Calibration aborts on invalid data, a >100 ms sample gap, or >2 seconds elapsed. J shows failure as CAL=0, BUSY=0; there is no automatic retry.

Detection trips at contrast <=50% of each baseline; recovery requires >=70%. Missing calibration, bad ADC readings, or sample age >100 ms block motion with SENSOR fault (128). Detection sets CLIFF fault (512). Runtime faults stop both wheels and latch; recovery never automatically restarts a motor. Sampling faults switch both LEDs off.

## Limits and lab verification

Thresholds, settling time, freshness limit and calibration stability limits are provisional, not experimentally validated. Negative contrast, values outside 12-bit range, or an LED-off reading below 200 are invalid. Zero contrast is a valid drop indication after calibration and rejects calibration. An LED-off value of 4095 is allowed because the pull-up can legitimately drive a dark reading to the ADC rail.

The TCRT5000 is a short-range reflective sensor, not a distance sensor: [Vishay datasheet](https://www.vishay.com/docs/83760/tcrt5000.pdf). Mounting height, dark floors, wet/reflective surfaces and sunlight must be tested. Ambient subtraction cannot diagnose every wiring failure or a stuck plausible ADC value.

Before any unrestrained driving, verify enable polarity, ADC readings, dark/light floor contrast, no optical cross-talk, disconnected sensors, one sensor over an artificial drop while the robot is physically restrained, fault latching, and required explicit X/A recovery. Never use a real stair edge for initial tests. Measure worst-case stop latency including ToF I2C calls, and confirm sensor placement gives adequate stopping distance.

This has been cross-compiled and host-tested, not validated on hardware. Pin setup and ADC startup are handwritten; CubeMX .ioc does not yet own these additions. Preserve them when regenerating.
