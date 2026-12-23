#ifndef ADXL345_H
#define ADXL345_H

#include "define.h"

#define MULBYTE_BYTE_EN 0x40
#define READ_OP  0x80

#define DATAFORMAT4G  0x01
#define DATAFORMATAD  0x31
#define START_ADD 0x32
#define DEVID         0x00
#define ADXL345_DEVID 0xE5
#define ADXL346_DEVID 0xE6

#define POWERCTRL     0x2D
#define RESET         0x00
#define MEASUREMODE   0x08


class ADXL345
{
private:
    ADXL345() = default;
    ~ADXL345() = default;
    ADXL345(const ADXL345&) = delete;
    ADXL345& operator=(const ADXL345&) = delete;

public:
    void adxl_write(uint8_t address, uint8_t value) const;
    void adxl_read(uint8_t address, uint8_t *rxdata, uint32_t size) const;
    void adxl_init() const;
    void run() const;
    static const ADXL345& getInstance()
    {
        static const ADXL345 adxl345;
        return adxl345;
    }
};



#endif