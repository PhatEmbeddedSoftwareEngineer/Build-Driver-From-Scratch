A project built from the ground up: developing custom libraries, writing peripheral drivers, and applying advanced programming techniques—such as the embedded structure patterns found in the Linux kernel.

Object-oriented programming implemented in C++.

The APIs have been verified on actual hardware; this repository is currently built for the STM32F401RET6 microcontroller.
Implementation of advanced communication techniques, including DMA and interrupts.

## Part I - Bare-metal drivers

This project uses a bare-metal, register-level design for the STM32F401RE. Peripheral registers are represented by C++ structs mapped to their memory addresses; the drivers configure those registers directly without HAL or Cube-generated startup code.

### Chapter 1 - Register-level foundation

[`Core/Inc/define.h`](Core/Inc/define.h) defines fixed-width types, peripheral base addresses, register layouts, bit/pin helpers, and UART/DMA/NVIC identifiers. The driver accesses RCC, GPIO, USART, DMA, SysTick, and NVIC registers through `volatile` pointers so reads and writes reach the hardware.

The clock driver can use either the internal HSI oscillator or an external HSE clock as the PLL input. The active application currently selects HSE and configures SYSCLK/HCLK to 84 MHz, the maximum system-clock frequency for the STM32F401RE. The linker memory map and bare-metal reset/startup flow are described in Chapter 10.

**Try it:** inspect USART1's status register through the register map:

```cpp
uint32_t status = UART1->SR;
if (status & BIT(5)) {
    // RXNE: a received byte is ready in the data register.
}
```

`BIT(n)` creates a mask for bit `n`; `UART1` is the mapped USART1 register block. Prefer the driver APIs in application code unless a chapter is specifically demonstrating direct register access.

### Chapter 2 - Clock tree: HSI/HSE and PLL

The clock driver in [`Core/Src/clock.cpp`](Core/Src/clock.cpp) provides two clock-source setups. Both configure the PLL and set APB1's PPRE1 field to `/2` before switching SYSCLK to the PLL. At HCLK = 84 MHz, PCLK1 is 42 MHz (within the STM32F401 limit), while APB2 remains undivided at PCLK2 = 84 MHz.

#### HSI source

[`ClockSource::clocking_HSI()`](Core/Src/clock.cpp) uses the internal 16 MHz HSI oscillator with PLLM = 8, PLLN = 168, and PLLP = 4:

```text
PLL input = HSI 16 MHz / PLLM 8 = 2 MHz
VCO       = 2 MHz * PLLN 168 = 336 MHz
SYSCLK    = 336 MHz / PLLP 4 = 84 MHz
```

#### HSE source (active configuration)

[`ClockSource::clocking_HSE()`](Core/Src/clock.cpp) enables HSE in **bypass mode**, then configures PLLM = 4, PLLN = 168, and PLLP = 4. With an 8 MHz external clock input:

```text
PLL input = HSE 8 MHz / PLLM 4 = 2 MHz
VCO       = 2 MHz * PLLN 168 = 336 MHz
SYSCLK    = 336 MHz / PLLP 4 = 84 MHz
```

HSE bypass expects a clock signal supplied to the HSE input (for example, an oscillator/MCO output), not a passive crystal by itself. Verify the board's HSE source and frequency: the PLL values above produce 84 MHz only when HSE is 8 MHz. The active `main()` calls `clocking_HSE()` before setting up SysTick and UART:

```cpp
CLOCK_TREE_DRIVER::ClockSource::instance().clocking_HSE();
systick_init(84000000 / 1000);  // 1 ms SysTick at 84 MHz
```

In `RCC->CFGR`, PPRE1 occupies bits 12:10; the code clears that field and writes the `/2` encoding before switching SYSCLK to PLL. `FREQ` is the HSI input frequency; `FREQ_UART1` and `FREQ_UART6` represent 84 MHz APB2, while `FREQ_UART2` represents 42 MHz APB1. UART baud calculations must use the clock actually reaching each USART.

### Chapter 3 - SysTick time base

[`systick_init()`](Core/Src/Uart.cpp) configures SysTick to generate an interrupt every 1 ms when called with `84000000 / 1000`, matching the configured 84 MHz HCLK. [`SysTick_Handler()`](Core/Src/main.cpp) increments the shared `s_ticks` counter. The `timer_expired()` helper uses that tick count to schedule work; the current application checks for received UART data every 500 ms.

**Try it:** initialize the 1 ms tick once, then poll a 500 ms timer from the main loop:

```cpp
systick_init(84000000 / 1000);

// In the main loop:
static uint32_t timer = 0;
static uint32_t start = 0;
if (DriverArmCotexM4::timer_expired(
        &timer, 500, DriverArmCotexM4::s_ticks, &start)) {
    // Run a periodic application task.
}
```

Do not call `systick_init()` repeatedly inside the loop. `timer_expired()` is also used by the current application in `feature_interrupt()` in [`Core/Src/main.cpp`](Core/Src/main.cpp).

### Chapter 4 - GPIO and alternate functions

The `GPIO` helpers in [`Core/Inc/Uart.h`](Core/Inc/Uart.h) set a pin's mode, select an alternate-function number, and write its output using the GPIO `BSRR` register. UART setup selects the MCU pins and alternate functions required to connect them to each USART:

| USART | TX pin | RX pin | Alternate function |
|---|---|---|---|
| USART1 | PA9 | PA10 | AF7 |
| USART2 | PA2 | PA3 | AF7 |
| USART6 | PA11 | PA12 | AF8 |

**Try it:** configure PA5 as a GPIO output and set it high or low:

```cpp
uint16_t led = PIN('A', 5);
DriverArmCotexM4::GPIO::gpio_set_mode(
    led, DriverArmCotexM4::OUTPUT);
DriverArmCotexM4::GPIO::gpio_write(led, true);  // Set high
DriverArmCotexM4::GPIO::gpio_write(led, false); // Set low
```

Choose a pin that is available on your board and is not being used by another peripheral.

### Chapter 5 - UART operation and polling helpers

[`DriverUART::uart_init()`](Core/Src/Uart.cpp) enables the selected USART clock, configures its TX/RX pins, calculates the baud-rate register value from the configured peripheral clock, and enables the USART, transmitter, and receiver. The application initializes USART1 and USART2 at 115200 baud. USART1 is on APB2; USART2 is on APB1, so their baud calculations use different peripheral-clock frequencies.

The driver provides register-level status and byte helpers for checking RX-ready, TX-ready, transmission-complete, and UART IDLE conditions. `uart_write_byte_for_polling()` and `uart_write_buf()` provide blocking transmit helpers. These are driver APIs; the current application's main data path uses DMA rather than polling each byte.

**Try it:** send a short string using blocking, byte-at-a-time polling:

```cpp
DriverArmCotexM4::DriverUART uart;
// Configure the active 84 MHz HSE-based clock tree before initializing the USART.
CLOCK_TREE_DRIVER::ClockSource::instance().clocking_HSE();
uart.uart_init(UART1, 115200);
char text[] = "Hello UART\r\n";
uart.uart_write_buf(UART1, text, sizeof(text) - 1);
```

`uart_write_buf()` waits for each byte's transmission to complete, so it is simple to test but blocks the caller. Do not initialize another `DriverUART` instance for the DMA application unless that instance also owns the DMA/FIFO setup.

### Chapter 6 - UART and NVIC interrupts

The driver contains helpers to enable/disable USART RXNE and TXE interrupts and to enable USART IRQs in the NVIC. The vector table in [`Core/Src/main.cpp`](Core/Src/main.cpp) maps USART1 and USART2 to their handlers.

In the current application, USART1's IDLE interrupt marks the end of a received burst and passes the newly received DMA data to the RX FIFO. A USART2 TXE handler is also present, but its byte source (`receivedByteDMA`) is not populated by the active application path. The earlier byte-at-a-time interrupt forwarding code is commented out, so this is not currently an active USART1-to-USART2 transfer.

**Try it (RXNE without DMA):** initialize USART1, enable its RXNE interrupt, and read the byte in the handler:

```cpp
// Initialization:
uartPollingMode.uart_init(UART1, 115200);
uartPollingMode.enable_RXEIE(UART1);

// In USART1_IRQHandler():
if (uartPollingMode.uart_read_ready(UART1)) {
    uint8_t byte = uartPollingMode.uart_read_byte(UART1);
    // Store byte or signal the main loop; keep ISR work short.
}
```

This is an alternative receive mode, not an extra step for the active DMA receiver. Do not enable RXNE byte handling alongside DMA reception unless the two paths are intentionally coordinated.

### Chapter 7 - DMA reception and transmission

The active DMA path uses USART1 with DMA2:

- **RX: DMA2 Stream 5.** Double-buffer mode alternates between two 128-byte memory buffers. At half-transfer (64 bytes), the ISR copies new data from the active buffer into the 1024-byte RX FIFO. At transfer-complete, it copies the remainder from the completed buffer while DMA has moved to the other buffer. USART IDLE copies any additional bytes from the active buffer when a burst pauses before HT or TC.
- **TX: DMA2 Stream 7.** Application data is queued in a 1024-byte TX FIFO. The driver copies up to 128 bytes at a time into a DMA TX buffer and starts a memory-to-peripheral transfer to USART1. The transfer-complete ISR starts the next queued chunk.

The DMA buffer sizes and FIFO sizes are defined in [`Core/Inc/Uart.h`](Core/Inc/Uart.h); configuration, ISR callbacks, and queue handling are implemented in [`Core/Src/Uart.cpp`](Core/Src/Uart.cpp).

**Try it:** the initialization used by the active application is:

```cpp
uartPollingMode.uart_init(UART1, 115200);
uartPollingMode.uart_dma2_init_tx(UART1);
uartPollingMode.uart_dma2_init_rx(UART1);
```

Then queue outgoing bytes and start the TX FIFO pump:

```cpp
uint16_t queued = uartPollingMode.uart_write(
    PORT_UART1, data, data_size);
if (queued != 0) {
    uartPollingMode.uart_poll_dma_tx(PORT_UART1);
}
```

For receive, the DMA/USART handlers feed the internal RX FIFO; application code retrieves bytes with `uart_read(PORT_UART1, buffer, sizeof(buffer))`. The vector table must point to `DMA2_Stream5_IRQHandler`, `DMA2_Stream7_IRQHandler`, and `USART1_IRQHandler`; the current project already does this. Do not call the ISR callbacks directly from application code.

### Chapter 8 - Application data flow and two USARTs

The current `main()` initializes USART1 and USART2 at 115200 baud, configures DMA RX/TX for USART1, and then repeatedly checks the RX FIFO. Every 100 ms, it services received UART data and reads the ADXL345; received UART bytes are queued for USART1 echo, while the accelerometer samples are printed as an XYZ line.

USART2 initialization and its interrupt handler demonstrate additional driver support, but the current application does not route received USART1 bytes to USART2 or receive bytes on USART2. A two-USART forwarding example would need to connect the USART1 RX data path to USART2's TX path and configure the required USART2 transmit mechanism; that end-to-end behavior is not implemented in the current `main()`.

The echo application is implemented in `feature_interrupt()` in [`Core/Src/main.cpp`](Core/Src/main.cpp): it reads up to 1024 bytes from the RX FIFO on each 100 ms poll, queues them in the TX FIFO, and starts DMA TX. TX chunks are sent consecutively by the DMA transfer-complete handler; the next chunk does not wait for another application poll.

**Try it on hardware:** connect a 3.3 V USB-UART adapter's TX to PA10, RX to PA9, and GND to board GND. Open a serial terminal at **115200, 8-N-1**, disable local echo, and set line ending to **None**. Send a payload of 129 characters, for example:

```text
0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!?0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!?@
```

The expected echo is the same 129 characters, in order, interleaved with periodic XYZ sample lines. Sending a continuous stream longer than the 1024-byte RX FIFO without allowing the application to drain it can overflow the FIFO; begin with short bursts and verify each echo.

**Try a USART1-to-USART2 polling bridge (alternative application):** instead of using DMA RX, poll USART1 for bytes and send each byte through USART2:

```cpp
uartPollingMode.uart_init(UART1, 115200);
uartPollingMode.uart_init(UART2, 115200);

while (1) {
    if (uartPollingMode.uart_read_ready(UART1)) {
        uint8_t byte = uartPollingMode.uart_read_byte(UART1);
        uartPollingMode.uart_write_byte_for_polling(UART2, byte);
    }
}
```

This example is mutually exclusive with the active DMA receive setup on USART1. Connect the host to USART1 RX and connect USART2 TX (PA2) to the receiving device's RX, with grounds shared.

### Chapter 9 - FIFO buffering and interrupt safety

[`FIFO`](Core/Inc/fifo.h) and [`Core/Src/fifo.cpp`](Core/Src/fifo.cpp) implement a fixed-size circular buffer with read/write pointers, occupied/free-size tracking, and optional lock/unlock callbacks. UART DMA callbacks use the FIFOs to decouple data arrival/transmission from application processing. The UART driver supplies critical-section callbacks that disable and re-enable CPU interrupts while updating FIFO data.

The low-level `_fifo_t` type is private to `FIFO` and exposed to `DriverUART` as a friend; application code normally uses the driver's UART FIFO APIs rather than creating a FIFO directly.

**Try it with the UART RX FIFO:** periodically drain whatever data is available:

```cpp
uint8_t data[64];
uint16_t count = uartPollingMode.uart_read(
    PORT_UART1, data, sizeof(data));
if (count != 0) {
    // Process data[0] through data[count - 1].
}
```

**Try it with the UART TX FIFO:** queue bytes and ask the DMA driver to transmit queued data:

```cpp
const uint8_t reply[] = {'O', 'K', '\r', '\n'};
uint16_t queued = uartPollingMode.uart_write(
    PORT_UART1, reply, sizeof(reply));
if (queued != 0) {
    uartPollingMode.uart_poll_dma_tx(PORT_UART1);
}
```

Both `uart_read()` and `uart_write()` return the number of bytes actually transferred to/from the FIFO. Check that count; a FIFO may have fewer bytes available than requested or insufficient free space.

### Chapter 10 - Startup, vector table, and memory layout

The project supplies its own startup code in [`Core/Src/main.cpp`](Core/Src/main.cpp). The reset handler sets the stack pointer, zeros `.bss`, copies initialized `.data` from Flash to RAM, runs global C++ constructors, and calls `main()`. The vector table includes the initial stack pointer, core exceptions, and STM32F401RE peripheral IRQ handlers.

[`link.ld`](link.ld) places the vector table, code, read-only data, and C++ constructor list in Flash; places `.data`, `.bss`, and a reserved stack area in RAM; and defines the linker symbols used by startup. The GNU Make build compiles the sources without HAL, CMSIS startup, or Cube-generated support files.

## Building

This bare-metal build compiles application sources from `Core/Src` and uses headers from `Core/Inc`. HAL, CMSIS startup, and Cube-generated support files are not part of the build. The reset handler and STM32F401RETx interrupt vectors are defined in `Core/Src/main.cpp`.

Install GNU Make and the GNU Arm Embedded Toolchain, then run these commands from the repository root:

```sh
make
make build/bare_metal.hex
make size
```

The ELF, BIN, HEX, and map outputs are written to `build/`. To remove generated files, run `make clean`.

## Flashing

Connect the probe to the board before running a flash target.

### J-Link

Run `make flash` (or its alias, `make flash-jlink`) to program the BIN at `0x08000000`, reset the MCU, and start it. The J-Link Commander commands are in `flash.jlink`.

The Makefile defaults to the J-Link installation bundled with STM32CubeIDE on the development machine, device `STM32F401RE`, SWD interface, and a 1 MHz clock. If J-Link is installed elsewhere, override the executable path and, if needed, the device, interface, or speed:

```sh
make flash JLINK="C:/path/to/JLink.exe" JLINK_DEVICE=STM32F401RE JLINK_IF=SWD JLINK_SPEED=1000
```

### ST-LINK

Install `st-flash`, connect an ST-LINK probe, and run:

```sh
make flash-stlink
```

This target also programs the BIN at `0x08000000` and resets the MCU.

## Debugging in VS Code

The workspace includes a Cortex-Debug launch configuration for the STM32F401RE using a J-Link probe. Install the [Cortex-Debug extension](https://marketplace.visualstudio.com/items?itemName=marus25.cortex-debug), GNU Arm Embedded Toolchain, and SEGGER J-Link software. Connect the J-Link probe to the board over SWD.

Open the repository folder in VS Code, then:

1. Build the firmware with `make`, or let the debug configuration run the `Build firmware` task automatically.
2. Open a source file such as `Core/Src/main.cpp` and click beside a line number to set a breakpoint.
3. Open **Run and Debug** (`Ctrl+Shift+D`), select **Debug STM32F401RE (J-Link)**, and press `F5`.
4. The debugger loads `build/bare_metal.elf` and runs to `main()`. Press `F5` again to continue to your breakpoint.

While paused, use `F10` to step over, `F11` to step into, and the Variables, Watch, Call Stack, and Registers views to inspect program state.

The paths to `arm-none-eabi-gdb` and `JLinkGDBServerCL.exe` in `.vscode/launch.json` are specific to the development machine and may need updating if the toolchains are installed elsewhere.

![VS Code paused at a breakpoint while debugging the firmware](docs/images/vscode-debug.png)

### Chapter 11 - Sensor Communication: ADXL345 and ADXL346 over SPI

This chapter explains how to connect an ADXL345-family breakout board to the STM32F401RE using SPI1, describes the firmware's SPI configuration, and shows how to read the three acceleration axes and view them over UART. The driver accesses peripheral registers directly, controls chip select through GPIO, uses polling transfers, and does not depend on HAL or `snprintf`.

Official datasheets: [Analog Devices ADXL345 Data Sheet (PDF)](https://www.analog.com/media/en/technical-documentation/data-sheets/ADXL345.pdf) and [ADXL346 Data Sheet (PDF)](https://www.analog.com/media/en/technical-documentation/data-sheets/ADXL346.pdf).

#### ADXL345 vs. ADXL346

Both parts are three-axis digital accelerometers and support SPI and I²C, but they are not interchangeable without checking the part number and device ID:

| Difference | ADXL345 | ADXL346 |
|---|---|---|
| `DEVID` register (`0x00`) | `0xE5` | `0xE6` |
| Selectable measurement ranges | ±2 g, ±4 g, ±8 g, ±16 g | ±2 g, ±4 g, ±8 g |
| Firmware identification | Compare the read ID with `ADXL345_DEVID` | Compare the read ID with `ADXL346_DEVID` |

Although both parts provide three-axis digital acceleration data over SPI or I²C, their device IDs and supported ranges differ. Check the exact chip marking and its datasheet when selecting ranges or interpreting output data.

**Current repository target:** although the driver files and class retain the `ADXL345` name, [`Core/Src/adxl345.cpp`](Core/Src/adxl345.cpp) currently waits for `ADXL346_DEVID` (`0xE6`). The current firmware therefore targets an ADXL346; if an ADXL345 returning `0xE5` is connected, initialization will remain in its ID-check loop. The earlier screenshot/video below documents the ADXL345 hardware test and should not be taken as evidence that the current ADXL346 configuration has been tested.

#### Identifying the breakout-board pins

The image below shows the ADXL345 breakout board used as the reference for the wiring table. Confirm the exact model of your own module before using the firmware, especially because the current driver checks for an ADXL346 device ID:

![ADXL345 breakout board with GND, VCC, CS, INT1, INT2, SDO, SDA, and SCL pins](https://raw.githubusercontent.com/PhatEmbeddedSoftwareEngineer/Build-Driver-From-Scratch/main/docs/images/adxl345-module.png)

#### Wiring to the STM32F401RE

| Breakout-board pin | Connect to STM32F401RE | Function in this SPI setup |
|---|---|---|
| GND | GND | Common ground between the sensor and MCU |
| VCC | According to the breakout-board voltage rating | Power the module; verify its input-voltage requirements |
| CS | PA4 | Active-low chip select, controlled by GPIO |
| SCL | PA5 | SPI1 SCK, alternate function AF5 |
| SDO | PA6 | SPI1 MISO: data from the sensor to the MCU |
| SDA | PA7 | SPI1 MOSI: data from the MCU to the sensor |
| INT1 | Not connected | Not used by the current firmware |
| INT2 | Not connected | Not used by the current firmware |

Connect the grounds together. In SPI mode, CS is high while the bus is idle and is driven low to select the sensor during a transaction. Do not tie CS permanently high as for I2C operation; the firmware controls it through PA4. Use logic levels compatible with the STM32F401RE.

#### STM32F401RE alternate-function reference

PA5, PA6, and PA7 are configured for SPI1 using AF5. The complete alternate-function map below can help when checking peripheral pin assignments:

![STM32F401RE alternate-function mapping table from AF0 through AF15](https://raw.githubusercontent.com/PhatEmbeddedSoftwareEngineer/Build-Driver-From-Scratch/main/docs/images/alternate-function-mapping.png)

#### SPI configuration: CPOL, CPHA, and clock rate

SPI1 operates in **mode 3**:

| Setting | Value | Meaning |
|---|---:|---|
| CPOL | 1 | SCK idles high |
| CPHA | 1 | Data is sampled on the second (falling) edge and changes on the first (rising) edge |
| Bit order | MSB first | The most-significant bit is transferred first |
| Frame size | 8 bits | Commands and data are transferred as bytes |
| Duplex | Full duplex | Each transmitted byte also clocks one received byte |
| NSS | Software-managed | PA4 is a separate GPIO chip-select; hardware NSS is not used |
| Prescaler | `/64` | With APB2 at 84 MHz, SCK is approximately 1.3125 MHz |

The driver waits for TXE before writing a byte and waits for RXNE before reading the received byte, preventing unread data from accumulating in the receive path. During a sensor read, the MCU sends `0x00` dummy bytes to generate clock pulses. At the end of a transaction, the driver waits for BSY to clear before releasing CS. These are blocking polling loops and currently have no timeout.

#### Initialization and reading sensor data

`ADXL345::adxl_init()` configures the SPI1 GPIO pins and peripheral, places `POWER_CTL` (`0x2D`) in standby, selects 100 Hz output, four-wire SPI, active-low interrupts, full-resolution mode, and the ±16 g range, then configures activity detection and enables measurement mode. Device-ID checking is currently disabled in the source.

Each read starts at `DATAX0` (`0x32`) and retrieves six consecutive bytes through `DATAZ1` in a single CS transaction. The read command sets both the read and multibyte bits. The driver combines each low/high byte pair into a signed 16-bit X, Y, or Z value. The output is in raw counts; it is not converted to g or calibrated.

Once initialization succeeds, each poll reads X/Y/Z and sends one line through UART2, for example:

```text
X: -12, Y: 4, Z: 246
```

UART2 is configured for **115200 baud, 8-N-1**. Signed integers are formatted manually and transmitted using the polling UART byte-write helper. The current call interval in `feature_interrupt()` is **100 ms**; the firmware also services the UART1 DMA echo path during the same polling cycle.

#### Hardware test result

The screenshot below shows the firmware streaming X/Y/Z readings to a serial terminal on **COM6 at 115200 baud, 8 data bits, no parity, and 1 stop bit (8-N-1)**. The captured samples are approximately X = 31–37, Y = -97 to -99, and Z = 59–62 raw counts. Small variations are visible across the captured samples.

![ADXL345 X, Y, and Z readings displayed in a serial terminal at 115200 baud](docs/images/adxl345-uart-test.png)

This video records an earlier bare-metal SPI test using an ADXL345 and shows live readings on the serial terminal. It predates the current UART2 output and activity-detection test:

[Watch the ADXL345 hardware test video](docs/videos/adxl345-driver-baremetal.mp4)

#### Activity detection milestone

**Hardware test passed:** gently touching or tapping the sensor module creates movement that triggers the `has activity` message on UART2.

The activity feature is configured and checked through these registers:

| Register | Address | Firmware setting | Purpose |
|---|---:|---|---|
| `BW_RATE` | `0x2C` | `0x0A` (100 Hz) | Samples acceleration at 100 Hz, or once every 10 ms |
| `ACT_INACT_CTL` | `0x27` | `0xF0` | Enables AC-coupled activity detection on X, Y, and Z |
| `THRESH_ACT` | `0x24` | `10` counts | Sets the activity threshold to about 625 mg (62.5 mg/LSB) |
| `INT_ENABLE` | `0x2E` | Bit 4 (`ACTIVITY`) | Enables the activity status source |
| `INT_SOURCE` | `0x30` | Read bit 4 | Reports activity; reading this register clears the latched source |
| `POWER_CTL` | `0x2D` | Bit 3 (`MEASURE`) | Starts measurement after configuration |

With AC coupling selected, movement is detected from acceleration changes rather than the steady gravity component. Activity on any enabled axis that exceeds the configured threshold sets the `ACTIVITY` status bit. The main loop polls `INT_SOURCE` every **100 ms** using the 1 ms SysTick time base, then prints `has activity` over UART2 when bit 4 is set. The sensor samples at 100 Hz (10 ms intervals), so the nominal wait for the next firmware check is up to about **100 ms**, in addition to sensor processing and UART transmission time. The activity status remains latched until `INT_SOURCE` is read, so the firmware does not need to poll at the sensor's full sample rate. This implementation polls the status register; it does not require wiring INT1 or INT2 to the MCU.

[Watch the ADXL345 activity detection test](docs/videos/adxl345-activity-detection.mp4)

#### Double-tap detection milestone

**Hardware test passed:** two quick taps on the sensor module trigger the `Double tap` message on UART2. The recorded test video demonstrates the feature:

[Watch the ADXL345 double-tap detection test](docs/videos/double-tap-adxl345.mp4)

Double-tap gestures are commonly used as a simple input on phones and smartwatches. Depending on the device and its software, a detected gesture can wake the display or invoke a shortcut or other quick action. This project demonstrates the sensor-level gesture detection and reports it over UART; it does not connect to or control a phone or smartwatch.

The double-tap feature uses these ADXL345 registers:

| Register | Address | Firmware setting | Purpose |
|---|---:|---|---|
| `THRESH_TAP` | `0x1D` | `24` counts | Tap acceleration threshold: about 1.5 g at 62.5 mg/LSB |
| `DUR` | `0x21` | `40` | Maximum tap duration above threshold: 25 ms at 625 µs/LSB |
| `LATENT` | `0x22` | `16` | Ignores a second tap for the first 20 ms after the first tap |
| `WINDOW` | `0x23` | `200` | Opens a 250 ms window after `LATENT` for the second tap |
| `TAP_AXES` | `0x2A` | `0x07` | Enables tap detection on X, Y, and Z |
| `INT_ENABLE` | `0x2E` | Bit 5 (`DOUBLE_TAP`) | Enables the double-tap interrupt source |
| `INT_SOURCE` | `0x30` | Read bit 5 | Reports a detected double tap; reading clears the latched source |

With these timing values, the second tap should occur approximately **20–270 ms** after the first and both taps must exceed the configured threshold. A single tap will not trigger this message. The main loop polls `INT_SOURCE` every **100 ms** and writes `Double tap` through UART2 when bit 5 is set; therefore, reporting may take up to about 100 ms after the sensor detects the event, plus UART transmission time. This implementation polls the status register and does not require wiring INT1 or INT2 to the MCU.

#### Free-fall detection

The firmware also configures the ADXL345 free-fall source. A free-fall event means that the measured acceleration on all three axes stays below the configured threshold for the required time; it is not, by itself, a determination that a person has fallen. This sensor-level signal can be used as an input to a wearable or phone feature, such as starting a fall-response workflow, but this project only reports the event over UART2.

| Register | Address | Firmware setting | Purpose |
|---|---:|---|---|
| `THRESH_FF` | `0x28` | `5` counts | Free-fall acceleration threshold: about 312.5 mg at 62.5 mg/LSB |
| `TIME_FF` | `0x29` | `20` counts | Requires the condition for 100 ms at 5 ms/LSB |
| `INT_ENABLE` | `0x2E` | Bit 2 (`FREE_FALL`) | Enables the free-fall status source |
| `INT_SOURCE` | `0x30` | Read bit 2 | Reports free fall; reading clears the latched source |

`BW_RATE` is configured for 100 Hz, so acceleration samples arrive every 10 ms. The free-fall condition must persist for about **100 ms** before the sensor sets its status bit. The main loop reads `INT_SOURCE` once every **100 ms** and checks bits 2, 4, and 5 from that same snapshot; this matters because reading `INT_SOURCE` clears its latched event flags. The UART message is `Free fall`, with up to about 100 ms of additional polling delay after the sensor recognizes the event. The firmware polls the status register, so INT1/INT2 do not need to be connected.

The firmware configuration builds, but free-fall behavior still needs to be verified on hardware. Do not drop the board to test it; use a controlled, secured setup.

To use the driver in another application, initialize the system clock, call `adxl_init()` once, initialize UART2, and then call `run()` periodically:

```cpp
ADXL345::getInstance().adxl_init();
uartPollingMode.uart_init(UART2, 115200);

// Call periodically after UART2 is ready:
ADXL345::getInstance().run();
```

A successful build or flash only confirms that the firmware was built or programmed; inspect the XYZ values in the serial terminal to confirm actual sensor communication.

## Part II - Event-driven state machine

The next part of the project introduces an event-driven state machine approach to organizing application behavior. Instead of making the main loop responsible for a growing set of condition checks, an event-driven state machine can represent behavior through explicit states, incoming events, and the transitions that connect them. This section is new and currently covers only the initial groundwork.

### Current foundation (work in progress)

For now, the repository contains two foundational headers only:

- [`Core/sm/sm_config.h`](Core/sm/sm_config.h) provides compile-time settings for queue sizes, feature flags, and limits such as the number of states, events, and transitions. The current state/event/transition limits are minimal defaults to allow the types to compile; update them to match the application before defining a real state machine.
- [`Core/sm/sm_types.h`](Core/sm/sm_types.h) defines the core data types, including event items and queues, state descriptors, transition records, and the state machine context. It also checks that important configuration values are within supported ranges at compile time.

Both headers are included through [`Core/Inc/define.h`](Core/Inc/define.h). The Makefile adds `Core` to the compiler's include search paths so the `sm/...` header paths resolve.

There is not yet a state machine engine, initialization/processing API, application state table, or runtime integration in this repository. The headers establish the configuration and data-model groundwork; the next step is to implement and test the engine, then connect it to an application feature.
