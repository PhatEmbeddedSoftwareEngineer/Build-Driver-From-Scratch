#ifndef ADXL345_H
#define ADXL345_H

#include "define.h"

#define MULBYTE_BYTE_EN 0x40
#define READ_OP  0x80

#define DATAFORMAT4G  0x01
#define DATAFORMAT2G  0x00
#define DATAFORMAT8G  0x02
#define DATAFORMAT16G  0x03
#define DATAFORMATAD  0x31
#define START_ADD 0x32
#define DEVID         0x00
#define ADXL345_DEVID 0xE5
#define ADXL346_DEVID 0xE6
#define ADXL345_REG_BW_RATE               0x2C        /**< bandwidth rate register */
#define POWERCTRL     0x2D
#define RESET         0x00
#define MEASUREMODE   0x08
#define ACT_INACT_CTL 0x27
#define AC_COUPLE_ACTIVITY BIT(7) | BIT(6) | BIT(5) | BIT(4)
#define THRESH_ACT  0x24
#define INT_ENABLE 0x2E
#define INT_SOURCE 0x30
#define THRESH_TAP 0x1D
#define DUR        0x21
#define WINDOW     0x23
#define LATEN      0x22
#define TAP_AXES   0x2A 
#define AXES_X_Y_Z BIT(0) | BIT(1) | BIT(2)
#define THRESH_FF  0x28
#define TIME_FF    0x29



typedef enum
{
    ADXL345_RATE_0P1            = 0x00,        /**< 0.1Hz */
    ADXL345_RATE_0P2            = 0x01,        /**< 0.2Hz */
    ADXL345_RATE_0P39           = 0x02,        /**< 0.39Hz */
    ADXL345_RATE_0P78           = 0x03,        /**< 0.78Hz */
    ADXL345_RATE_1P56           = 0x04,        /**< 1.56Hz */
    ADXL345_RATE_3P13           = 0x05,        /**< 3.13Hz */
    ADXL345_RATE_6P25           = 0x06,        /**< 6.25Hz */
    ADXL345_RATE_12P5           = 0x07,        /**< 12.5Hz */
    ADXL345_RATE_25             = 0x08,        /**< 25Hz */
    ADXL345_RATE_50             = 0x09,        /**< 50Hz */
    ADXL345_RATE_100            = 0x0A,        /**< 100Hz */
    ADXL345_RATE_200            = 0x0B,        /**< 200Hz */
    ADXL345_RATE_400            = 0x0C,        /**< 400Hz */
    ADXL345_RATE_800            = 0x0D,        /**< 800Hz */
    ADXL345_RATE_1600           = 0x0E,        /**< 1600Hz */
    ADXL345_RATE_3200           = 0x0F,        /**< 3200Hz */
    ADXL345_LOW_POWER_RATE_12P5 = 0x17,        /**< low power 12.5Hz */
    ADXL345_LOW_POWER_RATE_25   = 0x18,        /**< low power 25Hz */
    ADXL345_LOW_POWER_RATE_50   = 0x19,        /**< low power 50Hz */
    ADXL345_LOW_POWER_RATE_100  = 0x1A,        /**< low power 100Hz */
    ADXL345_LOW_POWER_RATE_200  = 0x1B,        /**< low power 200Hz */
    ADXL345_LOW_POWER_RATE_400  = 0x1C,        /**< low power 400Hz */
} adxl345_rate_t;

typedef enum
{
    ADXL345_SPI_WIRE_4 = 0x00,        /**< wire 4 */
    ADXL345_SPI_WIRE_3 = 0x01,        /**< wire 3 */
} adxl345_spi_wire_t;

typedef enum
{
    ADXL345_INTERRUPT_ACTIVE_LEVEL_HIGH = 0x00,        /**< interrupt active level high */
    ADXL345_INTERRUPT_ACTIVE_LEVEL_LOW  = 0x01,        /**< interrupt active level low */
} adxl345_interrupt_active_level_t;

typedef enum
{
    ADXL345_BOOL_FALSE = 0x00,        /**< false */
    ADXL345_BOOL_TRUE  = 0x01,        /**< true */
} adxl345_bool_t;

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
    void adxl345_set_rate(adxl345_rate_t rate) const;
    void adxl345_set_spi_wire(adxl345_spi_wire_t wire) const;

    void adxl345_set_interrupt_active_level(adxl345_interrupt_active_level_t active_level) const;
    void adxl345_set_full_resolution(adxl345_bool_t enable) const;
    void adxl345_set_data_format(uint8_t range) const;
    void adxl345_reg_power_ctl(uint8_t bit) const;
    void adxl345_reset() const;
    void adxl345_activity_mode(uint8_t mode) const;
    void adxl345_set_thresh_adct(uint8_t time) const;
    void adxl345_set_int_enable(uint8_t bit) const;
    void set_reg_thresh_tap(uint8_t range) const;
    void set_reg_dur(uint8_t range) const;
    uint8_t getInterruptSource() const;
    void set_reg_window(uint8_t range) const ;
    void set_reg_laten(uint8_t range) const ;
    void set_reg_tap_axes(uint8_t mode) const ;
    void set_reg_thresh_ff(uint8_t range) const ;
    void set_reg_time_ff(uint8_t time) const ;

    static const ADXL345& getInstance()
    {
        static const ADXL345 adxl345;
        return adxl345;
    }
};



#endif