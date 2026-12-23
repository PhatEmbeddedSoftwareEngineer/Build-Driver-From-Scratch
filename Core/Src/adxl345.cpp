#include "adxl345.h"
#include "spi.h"
#include "Uart.h"

extern DriverArmCotexM4::DriverUART uartPollingMode;

static inline void spin(volatile uint32_t count) {
  while (count--) asm("nop");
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
    uint8_t device_id = 0;
    const SPI_Driver& spi = SPI_Driver::getInstance();
    spi.spi_gpio_init();
    spi.spi_config();

    adxl_read(DEVID, &device_id, 1);
    
    while (device_id != ADXL346_DEVID)
    {
        // Sensor communication error
        adxl_read(DEVID, &device_id, 1);
        spin(100);
        //return;
    }
    char buffer[] = "connect ADXL345 sucess\n";
    uartPollingMode.uart_write_buf(UART1,buffer, sizeof(buffer)-1);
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

    uartPollingMode.uart_write_buf(UART1,"X: ", 3);
    uartPollingMode.uart_write_int16(x);
    uartPollingMode.uart_write_buf(UART1,", Y: ",5);
    uartPollingMode.uart_write_int16(y);
    uartPollingMode.uart_write_buf(UART1,", Z: ",5);
    uartPollingMode.uart_write_int16(z);
    uartPollingMode.uart_write_buf(UART1,"\r\n",2);
}