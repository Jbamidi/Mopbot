# Mopbot UART-only check

This separate image tests J4 USART2 on the fresh MAIN BOARD. Motors and pump remain disabled: PC8 shared nSLEEP low; PA8/PA9/PA10 PWM pins low; PD0/PD1 direction low. IMU power, cliff emitters and ToF XSHUT stay low. No sensor harness is required, and no command in this image can enable a load. SWD remains available. Existing diagnostics and integrated firmware are unchanged.

## Connect and run

1. **Disconnect the supply, ST-LINK and all loads before changing wiring or soldering.** Keep motor and pump loads disconnected for this test.
2. With the USB adapter disconnected from the PCB, power it from USB, select its 3.3 V setting and measure its TX idle voltage relative to adapter GND. It must be approximately 3.3 V. Do not assume the jumper also changes TX logic on this particular module.
3. Disconnect USB before wiring. Connect J4 pin 1 to adapter GND, J4 pin 2 (board TX / PD5) to adapter RX, and J4 pin 3 (board RX / PD6) to adapter TX. Leave adapter VCC, DTR, RTS and CTS disconnected. Continue using the board's normal protected supply.
4. Flash `build/mopbot_uart.hex` at 0x08000000 using the existing CubeProgrammer programming/verify/run procedure. No RAM command is required. Reset/run the board; do not leave the CPU halted. The integrated cleaning image is not used for this test.
5. Plug in the USB adapter, double-click `StartUartCheck.cmd`, select its COM port and Connect. The checker automatically sends a numbered PING every 2 seconds. Close other serial monitors/dashboard connections using that COM port. If `serial` is missing, run `../../desktop/mopbot_dashboard/Setup.cmd` once. Python with Tkinter and pyserial is required; both are installed on this workstation.
6. Expect a `TICK` line approximately once per second, and a matching `PONG` for each PING. The checker should say **PASS · UART works in both directions**. Let it run about 30 seconds: PONG count should keep increasing, timeout count should stay zero, and the board's `errors=0 outputs=OFF` should remain unchanged. Send a screenshot of that window if you want help interpreting the result.

The checker is already available as a separate native laptop window; it is not the full cleaning dashboard. This diagnostic uses simple ASCII, whereas the integrated firmware uses CRC-framed JSON.

## Expected text

```text
MOPBOT_UART_TEST READY baud=115200 outputs=OFF
TICK seq=1 ms=1000 rx=0 lines=0 errors=0 outputs=OFF
```

The one-time READY line may occur before the laptop connects; missing only that banner is fine. The repeating TICK lines establish board-to-laptop TX. The checker sends `PING 1` followed by newline and the board replies `PONG 1`, establishing the complete laptop-to-board-to-laptop path. In a terminal, use 115200 baud, 8 data bits, no parity, 1 stop bit, no flow control; send newline-terminated `PING 123`, `STATUS`, or arbitrary printable text. Arbitrary text returns `ECHO <text>`. CRLF and LF are supported; maximum line length is 63 characters. Binary or oversized lines are discarded until newline and reported as an error, then parsing recovers.

If TICK arrives but PONG does not, inspect adapter TX → J4-3 / PD6 and shared GND. If nothing arrives, check COM selection, verified firmware/run state, baud, GND and J4-2 / PD5 → adapter RX. Garbled data suggests baud/voltage/GND/wiring problems. Do not swap wires while powered. `outputs=FAULT` means the output-safety check latched a fault; stop and inspect rather than continuing.

## Optional CubeProgrammer RAM view

Read 0x40 bytes at 0x20000000, 32-bit width, Hot plug while the CPU runs. Values are hexadecimal in CubeProgrammer. No writes needed.

| Address | Field |
|---|---|
| 0x20000000 | Magic 0x4D4F5055 |
| 0x20000004 | Milliseconds since run |
| 0x20000008 | Fault: 0 normal, 1 exception, 2 output latch fault |
| 0x2000000C | Output latches currently off: 1 expected |
| 0x20000010 | Baud: 115200 decimal / 0x1C200 |
| 0x20000014 | Transmitted bytes |
| 0x20000018 | Received bytes |
| 0x2000001C | Received complete lines |
| 0x20000020 | Accepted PING lines |
| 0x20000024 | UART / invalid-line errors |
| 0x20000028 | Last received byte |
| 0x2000002C | Report sequence |
| 0x20000030 | TX timeouts |
| 0x20000034 | RX ring overflow count |
| 0x20000038 | Last received line length |
| 0x2000003C | Reserved |

## Software verification

`build.ps1` compiles with warnings as errors, exports HEX/BIN and executes the compiled ARM code under modeled peripherals. Checks cover exact pin/baud configuration, all disabled outputs, UART RX interrupt/ring, PING/PONG, echo/status, line overflow recovery, UART errors, RX overflow, bounded TX timeout, SysTick and latched output guard. `python -m unittest discover -s . -p test_monitor.py -v` checks the laptop matching-PONG and timeout logic. Native window layout was opened and inspected without opening any serial port. Physical UART communication remains to be tested by the user.

HEX SHA256: `02377698B300E5E196D2CFF09335AFAD480F49BD05222D9637CD6E5A82F8FA26`.
