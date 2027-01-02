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

    // adxl_read(DEVID, &device_id, 1);
    
    // while (device_id != ADXL346_DEVID)
    // {
    //     // Sensor communication error
    //     adxl_read(DEVID, &device_id, 1);
    //     spin(100);
    //     //return;
    // }
    // char buffer[] = "connect ADXL345 sucess\n";
    // uartPollingMode.uart_write_buf(UART1,buffer, sizeof(buffer)-1);
    adxl345_reset();
    adxl345_set_rate(ADXL345_RATE_100);
    adxl345_set_spi_wire(ADXL345_SPI_WIRE_4);
    adxl345_set_interrupt_active_level(ADXL345_INTERRUPT_ACTIVE_LEVEL_LOW);
    adxl345_set_full_resolution(ADXL345_BOOL_TRUE);
    //set data format in adxl345
    adxl345_set_data_format(DATAFORMAT16G);// +-16g
    adxl345_activity_mode(AC_COUPLE_ACTIVITY);
    adxl345_set_thresh_adct(10); // Activity threshold: 10 * 62.5 mg = 625 mg
    set_reg_thresh_tap(24); // Tap threshold: 24 * 62.5 mg = 1.5 g
    set_reg_dur(40); // Maximum tap duration: 40 * 625 us = 25 ms
    set_reg_window(200); // Second-tap window: 200 * 1.25 ms = 250 ms
    set_reg_laten(16); // Ignore second tap for 16 * 1.25 ms = 20 ms
    set_reg_tap_axes(AXES_X_Y_Z); // Enable tap detection on X, Y, and Z
    set_reg_thresh_ff(5); // Free-fall threshold: 5 * 62.5 mg = 312.5 mg
    set_reg_time_ff(20); // Free-fall duration: 20 * 5 ms = 100 ms
    adxl345_set_int_enable(BIT(4) | BIT(5) | BIT(2));

    //measure mode in power ctrl
	adxl345_reg_power_ctl(MEASUREMODE);
}

void ADXL345::run() const
{
    static uint8_t data_rx[6];

    adxl_read(START_ADD, data_rx, sizeof(data_rx));

    int16_t x = (int16_t)(((uint16_t)data_rx[1] << 8) | data_rx[0]);
    int16_t y = (int16_t)(((uint16_t)data_rx[3] << 8) | data_rx[2]);
    int16_t z = (int16_t)(((uint16_t)data_rx[5] << 8) | data_rx[4]);

    uartPollingMode.uart_write_buf(UART2, "X: ", 3);
    uartPollingMode.uart_write_int16(UART2, x);
    uartPollingMode.uart_write_buf(UART2, ", Y: ", 5);
    uartPollingMode.uart_write_int16(UART2, y);
    uartPollingMode.uart_write_buf(UART2, ", Z: ", 5);
    uartPollingMode.uart_write_int16(UART2, z);
    uartPollingMode.uart_write_buf(UART2, "\r\n", 2);
}

void ADXL345::adxl345_set_rate(adxl345_rate_t rate) const
{
    uint8_t _byte;
    this->adxl_read(ADXL345_REG_BW_RATE, &_byte, 1);
    _byte &= ~(0x1F);                                                                         /* clear rate */
    _byte |= rate;  

    this->adxl_write(ADXL345_REG_BW_RATE, _byte);
}

void ADXL345::adxl345_set_spi_wire(adxl345_spi_wire_t wire) const
{
    uint8_t _byte;
    this->adxl_read(DATAFORMATAD, &_byte, 1);
    _byte &= ~(1 << 6);                                                                       /* clear rate */
    _byte |= (wire << 6);

    this->adxl_write(DATAFORMATAD, _byte);
}

void ADXL345::adxl345_set_interrupt_active_level(adxl345_interrupt_active_level_t active_level) const
{
    uint8_t _byte;
    this->adxl_read(DATAFORMATAD, &_byte, 1);
    _byte &= ~(1 << 5);                                                                       /* clear rate */
    _byte |= (active_level << 5);

    this->adxl_write(DATAFORMATAD, _byte);
}

void ADXL345::adxl345_set_full_resolution(adxl345_bool_t enable) const
{
    uint8_t _byte;
    this->adxl_read(DATAFORMATAD, &_byte, 1);
    _byte &= ~(1 << 3);                                                                       /* clear rate */
    _byte |= (enable << 3);

    this->adxl_write(DATAFORMATAD, _byte);
}

void ADXL345::adxl345_set_data_format(uint8_t range) const
{
    uint8_t _byte;
    this->adxl_read(DATAFORMATAD, &_byte, 1);
    _byte &= (uint8_t)~0x03U;
    _byte |= range & 0x03U;

    this->adxl_write(DATAFORMATAD, _byte);
}

void ADXL345::adxl345_reg_power_ctl(uint8_t bit) const 
{
    uint8_t _byte;
    this->adxl_read(POWERCTRL, &_byte, 1);
    _byte &= ~ ( bit);
    _byte |= bit;
    this->adxl_write(POWERCTRL, _byte);
}

void ADXL345::adxl345_reset() const
{
    uint8_t _byte;
    _byte = RESET;
    this->adxl_write(POWERCTRL, _byte);
}

void ADXL345::adxl345_activity_mode(uint8_t mode) const 
{
    uint8_t _byte;
    this->adxl_read(ACT_INACT_CTL, &_byte, 1);
   _byte &= ~ ( mode);
    _byte |= mode;

    this->adxl_write(ACT_INACT_CTL, _byte);
}

void ADXL345::adxl345_set_thresh_adct(uint8_t time) const 
{
    uint8_t _byte;
    this->adxl_read(THRESH_ACT, &_byte, 1);
    _byte = time;

    this->adxl_write(THRESH_ACT, _byte);
}

void ADXL345::adxl345_set_int_enable(uint8_t bit) const 
{
    uint8_t _byte;
    this->adxl_read(INT_ENABLE, &_byte, 1);
    _byte &= ~ bit;
    _byte |= bit;

    this->adxl_write(INT_ENABLE, _byte);   
}

uint8_t ADXL345::getInterruptSource() const
{
    uint8_t _byte;
    this->adxl_read(INT_SOURCE, &_byte, 1);
    return _byte;
}

void ADXL345::set_reg_thresh_tap(uint8_t range) const 
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(THRESH_TAP, _byte);   
}

void ADXL345::set_reg_dur(uint8_t range) const 
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(DUR, _byte);   
}

void ADXL345::set_reg_window(uint8_t range) const 
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(WINDOW, _byte);   
}

void ADXL345::set_reg_laten(uint8_t range) const 
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(LATEN, _byte);  
}

void ADXL345::set_reg_tap_axes(uint8_t mode) const 
{
    uint8_t _byte;
    this->adxl_read(TAP_AXES, &_byte, 1);
   _byte &= ~ ( mode);
    _byte |= mode;

    this->adxl_write(TAP_AXES, _byte);
}

void ADXL345::set_reg_thresh_ff(uint8_t range) const
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(THRESH_FF, _byte);
}

void ADXL345::set_reg_time_ff(uint8_t range) const
{
    uint8_t _byte;
    _byte = range;
    this->adxl_write(TIME_FF, _byte);
}