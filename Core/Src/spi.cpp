#include "spi.h"
#include "Uart.h"

const DriverArmCotexM4::GPIO& DriverArmCotexM4::GPIO::getInstance()
{
    static const DriverArmCotexM4::GPIO object;
    return object;
}

const SPI_Driver& SPI_Driver::getInstance()
{
    static const SPI_Driver object;
    return object;
}

void SPI_Driver::cs_enable(void) const
{
    DriverArmCotexM4::GPIO::gpio_write(PIN('A', 4), false);
}

void SPI_Driver::cs_disable(void) const
{
    DriverArmCotexM4::GPIO::gpio_write(PIN('A', 4), true);
}

void SPI_Driver::spi_receive(uint8_t *data, uint32_t size) const
{
    volatile uint8_t *data_register =
        reinterpret_cast<volatile uint8_t *>(&SPI1->dr);

    while (size != 0)
    {
        while ((SPI1->sr & BIT(1)) == 0) {}
        *data_register = 0;
        while ((SPI1->sr & BIT(0)) == 0) {}
        *data++ = *data_register;
        --size;
    }

    while ((SPI1->sr & BIT(7)) != 0) {}
}

void SPI_Driver::spi_transmit(const uint8_t *data, uint32_t size) const
{
    volatile uint8_t *data_register =
        reinterpret_cast<volatile uint8_t *>(&SPI1->dr);

    while (size != 0)
    {
        while ((SPI1->sr & BIT(1)) == 0) {}
        *data_register = *data++;
        while ((SPI1->sr & BIT(0)) == 0) {}
        (void)*data_register;
        --size;
    }

    while ((SPI1->sr & BIT(7)) != 0) {}
}

void SPI_Driver::spi_config() const
{
    //ENABLE SPI1
	RCC->APB2ENR |= BIT(12);

    //DISABLE SPI
	SPI1->cr1 &=~ BIT(6);

    // Set SPI clock to APB2 / 64.
	SPI1->cr1 &= ~BIT(3);
	SPI1->cr1 &= ~BIT(4);
	SPI1->cr1 &= ~BIT(5);

	SPI1->cr1 |= BIT(5);
	SPI1->cr1 |= BIT(3);

    //setting the bus mode
	SPI1->cr1 |= BIT(0); //CPHA
	SPI1->cr1 |= BIT(1); //CPOL

    //SET AS FULL DUPLEX
	SPI1->cr1 &= ~BIT(10);

    //SETTING MSB FIRST
	SPI1->cr1 &= ~BIT(7);

    //MASTER CONFIGURATION
	SPI1->cr1 |= BIT(2); //MASTER

    //SETTING DATA FRAME FORMAT TO 8 BIT
	SPI1->cr1 &= ~BIT(11);

    //SOFTWARE SLAVE SELECT
	SPI1->cr1 |= BIT(9);
	SPI1->cr1 |= BIT(8);

    //ENABLE SPI
	SPI1->cr1 |= BIT(6);
}

void SPI_Driver::spi_gpio_init(void) const
{
    const DriverArmCotexM4::GPIO& GPIOA =
        DriverArmCotexM4::GPIO::getInstance();
    uint8_t AF5 = 5;           // Alternate function
    uint16_t spi1_nss = PIN('A', 4);
    uint16_t spi1_sck = PIN('A', 5);
    uint16_t spi1_miso = PIN('A', 6);
    uint16_t spi1_mosi = PIN('A', 7);

    GPIOA.gpio_set_mode(spi1_sck, DriverArmCotexM4::GPIO_Mode_Type::AF);
    GPIOA.gpio_set_mode(spi1_miso, DriverArmCotexM4::GPIO_Mode_Type::AF);
    GPIOA.gpio_set_mode(spi1_mosi, DriverArmCotexM4::GPIO_Mode_Type::AF);
    GPIOA.gpio_set_mode(spi1_nss, DriverArmCotexM4::GPIO_Mode_Type::OUTPUT);
    GPIOA.gpio_write(spi1_nss, true);

    GPIOA.gpio_set_af(spi1_sck, AF5);
    GPIOA.gpio_set_af(spi1_miso, AF5);
    GPIOA.gpio_set_af(spi1_mosi, AF5);
}
