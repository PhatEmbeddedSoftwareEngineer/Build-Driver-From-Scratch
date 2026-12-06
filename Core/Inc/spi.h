#ifndef SPI_H
#define SPI_H

#include "define.h"

class SPI_Driver
{
private:
    SPI_Driver() = default;
    ~SPI_Driver() = default;
    SPI_Driver(const SPI_Driver&) = delete;
    SPI_Driver& operator=(const SPI_Driver&) = delete;
public:
    static const SPI_Driver& getInstance();
    void cs_enable(void) const;
    void cs_disable(void) const;
    void spi_gpio_init(void) const;
    void spi_config(void) const;
    void spi_transmit(const uint8_t *data, uint32_t size) const;
    void spi_receive(uint8_t *data, uint32_t size) const;

};

#endif