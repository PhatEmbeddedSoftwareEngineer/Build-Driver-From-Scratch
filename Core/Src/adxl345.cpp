#include "adxl345.h"
#include "spi.h"
#include "Uart.h"

extern DriverArmCotexM4::DriverUART uartPollingMode;

namespace {
void uart_write_text(const char *text)
{
    while (*text != '\0') {
        uartPollingMode.uart_write_byte_for_polling(UART1,
                                                    (uint8_t)*text++);
    }
}

void uart_write_int16(int16_t value)
{
    uint32_t magnitude = value < 0
        ? (uint32_t)(-(int32_t)value)
        : (uint32_t)value;
    char digits[5];
    uint8_t count = 0;

    if (value < 0) {
        uartPollingMode.uart_write_byte_for_polling(UART1, '-');
    }

    do {
        digits[count++] = (char)('0' + (magnitude % 10));
        magnitude /= 10;
    } while (magnitude != 0);

    while (count != 0) {
        uartPollingMode.uart_write_byte_for_polling(
            UART1, (uint8_t)digits[--count]);
    }
}
}

void ADXL345::adxl_read(uint8_t address, uint8_t *rxdata, uint32_t size) const
{
    address |= READ_OP;
    if (size > 1) {
        address |= MULBYTE_BYTE_EN;
    }

    const SPI_Driver& spi = SPI_Driver::getInstance();
    spi.cs_enable();

    spi.spi_transmit(&address, 1);
    spi.spi_receive(rxdata, size);

    spi.cs_disable();
}

void ADXL345::adxl_write(uint8_t address, uint8_t value) const
{
	uint8_t data[2];

	data[0] = address & 0x3F;
	data[1] = value;

	const SPI_Driver& spi = SPI_Driver::getInstance();
    spi.cs_enable();

	spi.spi_transmit(data,2);

	spi.cs_disable();
}

void ADXL345::adxl_init() const
{
    const SPI_Driver& spi = SPI_Driver::getInstance();
    spi.spi_gpio_init();
    spi.spi_config();

    //set data format in adxl345
	adxl_write(DATAFORMATAD,DATAFORMAT4G);

    adxl_write(POWERCTRL,RESET);

    //measure mode in power ctrl
	adxl_write(POWERCTRL,MEASUREMODE);
}

void ADXL345::run() const
{
    static uint8_t data_rx[6];

    adxl_read(START_ADD, data_rx, sizeof(data_rx));

    int16_t x = (int16_t)(((uint16_t)data_rx[1] << 8) | data_rx[0]);
    int16_t y = (int16_t)(((uint16_t)data_rx[3] << 8) | data_rx[2]);
    int16_t z = (int16_t)(((uint16_t)data_rx[5] << 8) | data_rx[4]);

    uart_write_text("X: ");
    uart_write_int16(x);
    uart_write_text(", Y: ");
    uart_write_int16(y);
    uart_write_text(", Z: ");
    uart_write_int16(z);
    uart_write_text("\r\n");
}