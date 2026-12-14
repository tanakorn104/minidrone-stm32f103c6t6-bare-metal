#pragma once
#include <cstdint>
#include "tkinit.hpp"

namespace TK
{
    // ================= I2C Register Bitfields =================
    template <uintptr_t wordAddr>
    struct I2C_CR1
    {
        using PE = rw_bits<wordAddr, 0, 1>;
        using SMBUS = rw_bits<wordAddr, 1, 1>;
        using SMBTYPE = rw_bits<wordAddr, 3, 1>;
        using ENARP = rw_bits<wordAddr, 4, 1>;
        using ENPEC = rw_bits<wordAddr, 5, 1>;
        using ENGC = rw_bits<wordAddr, 6, 1>;
        using NOSTRETCH = rw_bits<wordAddr, 7, 1>;
        using START = rw_bits<wordAddr, 8, 1>;
        using STOP = rw_bits<wordAddr, 9, 1>;
        using ACK = rw_bits<wordAddr, 10, 1>;
        using POS = rw_bits<wordAddr, 11, 1>;
        using PEC = rw_bits<wordAddr, 12, 1>;
        using ALERT = rw_bits<wordAddr, 13, 1>;
        using SWRST = rw_bits<wordAddr, 15, 1>;
    };

    template <uintptr_t wordAddr>
    struct I2C_CR2
    {
        using FREQ = rw_bits<wordAddr, 0, 6>;
        using ITERREN = rw_bits<wordAddr, 8, 1>;
        using ITEVTEN = rw_bits<wordAddr, 9, 1>;
        using ITBUFEN = rw_bits<wordAddr, 10, 1>;
        using DMAEN = rw_bits<wordAddr, 11, 1>;
        using LAST = rw_bits<wordAddr, 12, 1>;
    };

    template <uintptr_t wordAddr>
    struct I2C_SR1
    {
        using SB = rw_bits<wordAddr, 0, 1>;
        using ADDR = rw_bits<wordAddr, 1, 1>;
        using BTF = rw_bits<wordAddr, 2, 1>;
        using ADD10 = rw_bits<wordAddr, 3, 1>;
        using STOPF = rw_bits<wordAddr, 4, 1>;
        using RXNE = rw_bits<wordAddr, 6, 1>;
        using TXE = rw_bits<wordAddr, 7, 1>;
        using BERR = rw_Atomic_bits<wordAddr, 8, 1>;     // rc_w0
        using ARLO = rw_Atomic_bits<wordAddr, 9, 1>;     // rc_w0
        using AF = rw_Atomic_bits<wordAddr, 10, 1>;      // rc_w0
        using OVR = rw_Atomic_bits<wordAddr, 11, 1>;     // rc_w0
        using TIMEOUT = rw_Atomic_bits<wordAddr, 14, 1>; // rc_w0
    };

    template <uintptr_t wordAddr>
    struct I2C_SR2
    {
        using MSL = rw_bits<wordAddr, 0, 1>;
        using BUSY = rw_bits<wordAddr, 1, 1>;
        using TRA = rw_bits<wordAddr, 2, 1>;
        using GENCALL = rw_bits<wordAddr, 4, 1>;
        using DUALF = rw_bits<wordAddr, 7, 1>;
    };

    template <uintptr_t wordAddr>
    struct I2C_CCR
    {
        using CCR = rw_bits<wordAddr, 0, 12>;
        using DUTY = rw_bits<wordAddr, 14, 1>;
        using FS = rw_bits<wordAddr, 15, 1>;
    };

    template <uintptr_t wordAddr>
    struct I2C_TRISE
    {
        using TRISE = rw_bits<wordAddr, 0, 6>;
    };

    template <uintptr_t BaseAddress>
    struct I2C
    {
        using CR1 = I2C_CR1<BaseAddress + 0x00>;
        using CR2 = I2C_CR2<BaseAddress + 0x04>;
        using SR1 = I2C_SR1<BaseAddress + 0x14>;
        using SR2 = I2C_SR2<BaseAddress + 0x18>;
        using CCR = I2C_CCR<BaseAddress + 0x1C>;
        using TRISE = I2C_TRISE<BaseAddress + 0x20>;

        static inline void writeData(uint8_t value)
        {
            *reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x10) = value;
        }

        static inline uint8_t readData()
        {
            return static_cast<uint8_t>(*reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x10) & 0xFF);
        }

        static inline void clearAddrFlag()
        {
            (void)*reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x14);
            (void)*reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x18);
        }
    };

    // ================= I2C1 Master Driver =================
    template <uint32_t pclk1_hz = 8000000>
    class I2c1Driver
    {
        using RCC = TK::RCC<0x40021000>;
        using GPIOB = TK::GPIO<0x40010C00>;
        using HW = TK::I2C<0x40005400>;

        static constexpr uint32_t DEFAULT_TIMEOUT = 20000;

        template <typename FlagBit>
        static bool waitFlag()
        {
            uint32_t timeout = DEFAULT_TIMEOUT;
            while (!FlagBit::read())
            {
                if (--timeout == 0 || HW::SR1::AF::read() || HW::SR1::BERR::read() || HW::SR1::ARLO::read())
                {
                    HW::SR1::AF::setInvsr(0);
                    HW::SR1::BERR::setInvsr(0);
                    HW::SR1::ARLO::setInvsr(0);
                    HW::CR1::STOP::set(1);
                    return false;
                }
            }
            return true;
        }

        static bool waitBusFree()
        {
            uint32_t timeout = DEFAULT_TIMEOUT;
            while (HW::SR2::BUSY::read())
            {
                if (--timeout == 0)
                {
                    return false;
                }
            }
            return true;
        }

    public:
        template <uint32_t i2c_hz = 100000>
        static void init()
        {
            static_assert(pclk1_hz >= 2000000 && pclk1_hz <= 36000000, "PCLK1 must be between 2 MHz and 36 MHz");

            RCC::APB2ENR::AFIOEN::set(1);
            RCC::APB2ENR::IOPBEN::set(1);
            RCC::APB1ENR::I2C1EN::set(1);

            // PB6 = I2C1_SCL, PB7 = I2C1_SDA -> Alternate Function Open-Drain 50MHz
            GPIOB::CRL::PIN6::set(PinMode::AF_OpenDrain);
            GPIOB::CRL::PIN7::set(PinMode::AF_OpenDrain);

            // Software Reset เคลียร์บัสค้าง (SWRST จะล้างค่า CR2/CCR/TRISE เป็น 0)
            HW::CR1::SWRST::set(1);
            HW::CR1::SWRST::set(0);

            constexpr uint32_t freq_mhz = pclk1_hz / 1000000;
            HW::CR2::FREQ::set(freq_mhz);

            if (i2c_hz <= 100000)
            {
                constexpr uint32_t raw_ccr = (pclk1_hz + (2 * i2c_hz - 1)) / (2 * i2c_hz);
                constexpr uint32_t ccr_val = (raw_ccr < 4) ? 4 : raw_ccr;
                HW::CCR::FS::set(0);
                HW::CCR::DUTY::set(0);
                HW::CCR::CCR::set(ccr_val);
                HW::TRISE::TRISE::set(freq_mhz + 1);
            }
            else
            {
                constexpr uint32_t raw_ccr = (pclk1_hz + (3 * i2c_hz - 1)) / (3 * i2c_hz);
                constexpr uint32_t ccr_val = (raw_ccr < 1) ? 1 : raw_ccr;
                constexpr uint32_t trise_val = ((freq_mhz * 300 + 999) / 1000) + 1;
                HW::CCR::FS::set(1);
                HW::CCR::DUTY::set(0);
                HW::CCR::CCR::set(ccr_val);
                HW::TRISE::TRISE::set(trise_val);
            }

            HW::CR1::PE::set(1);
        }

        static bool writeReg(uint8_t devAddr, uint8_t regAddr, uint8_t data)
        {
            if (!waitBusFree())
                return false;

            HW::CR1::START::set(1);
            if (!waitFlag<HW::SR1::SB>())
                return false;

            HW::writeData(static_cast<uint8_t>(devAddr << 1));
            if (!waitFlag<HW::SR1::ADDR>())
                return false;
            HW::clearAddrFlag();

            if (!waitFlag<HW::SR1::TXE>())
                return false;
            HW::writeData(regAddr);

            if (!waitFlag<HW::SR1::TXE>())
                return false;
            HW::writeData(data);

            if (!waitFlag<HW::SR1::BTF>())
                return false;
            HW::CR1::STOP::set(1);
            return true;
        }

        static bool readBytes(uint8_t devAddr, uint8_t regAddr, uint8_t *buf, uint8_t len)
        {
            if (len == 0 || !waitBusFree())
                return false;

            // 1. ส่งเลข Register ปลายทาง (โหมด Write)
            HW::CR1::START::set(1);
            if (!waitFlag<HW::SR1::SB>())
                return false;

            HW::writeData(static_cast<uint8_t>(devAddr << 1));
            if (!waitFlag<HW::SR1::ADDR>())
                return false;
            HW::clearAddrFlag();

            if (!waitFlag<HW::SR1::TXE>())
                return false;
            HW::writeData(regAddr);
            if (!waitFlag<HW::SR1::TXE>())
                return false;

            // 2. ส่ง Repeated START เพื่อสลับเป็นโหมด Read
            HW::CR1::START::set(1);
            if (!waitFlag<HW::SR1::SB>())
                return false;

            HW::writeData(static_cast<uint8_t>((devAddr << 1) | 0x01));
            if (!waitFlag<HW::SR1::ADDR>())
                return false;

            if (len == 1)
            {
                HW::CR1::ACK::set(0);
                HW::clearAddrFlag();
                HW::CR1::STOP::set(1);

                if (!waitFlag<HW::SR1::RXNE>())
                    return false;
                buf[0] = HW::readData();
            }
            else
            {
                HW::CR1::ACK::set(1);
                HW::clearAddrFlag();

                for (uint8_t i = 0; i < len; i++)
                {
                    if (i == len - 1)
                    {
                        HW::CR1::ACK::set(0);
                        HW::CR1::STOP::set(1);
                    }
                    if (!waitFlag<HW::SR1::RXNE>())
                        return false;
                    buf[i] = HW::readData();
                }
            }
            return true;
        }

        static bool readReg(uint8_t devAddr, uint8_t regAddr, uint8_t &data)
        {
            return readBytes(devAddr, regAddr, &data, 1);
        }
    };

    // ================= MPU6050 Driver (IMU) =================
    template <typename I2cBus = I2c1Driver<>>
    class Mpu6050
    {
    public:
        static constexpr uint8_t DEFAULT_ADDR = 0x68;

        struct RawData
        {
            int16_t ax, ay, az;
            int16_t temp;
            int16_t gx, gy, gz;
        };

        // dlpf_cfg: 3 (~44Hz), gyro_fs: 1 (±500 dps), accel_fs: 1 (±4g)
        static bool init(uint8_t addr = DEFAULT_ADDR, uint8_t dlpf_cfg = 3, uint8_t gyro_fs = 1, uint8_t accel_fs = 1)
        {
            uint8_t who = 0;
            if (!I2cBus::readReg(addr, 0x75, who) || (who != 0x68 && who != 0x70))
            {
                return false;
            }

            if (!I2cBus::writeReg(addr, 0x6B, 0x01))
                return false; // ปลุกชิป + ใช้ PLL แกน X Gyro
            if (!I2cBus::writeReg(addr, 0x1A, dlpf_cfg & 0x07))
                return false;
            if (!I2cBus::writeReg(addr, 0x1B, static_cast<uint8_t>((gyro_fs & 0x03) << 3)))
                return false;
            if (!I2cBus::writeReg(addr, 0x1C, static_cast<uint8_t>((accel_fs & 0x03) << 3)))
                return false;
            return true;
        }

        static bool readRaw(RawData &out, uint8_t addr = DEFAULT_ADDR)
        {
            uint8_t raw[14];
            if (!I2cBus::readBytes(addr, 0x3B, raw, 14))
            {
                return false;
            }

            out.ax = static_cast<int16_t>((raw[0] << 8) | raw[1]);
            out.ay = static_cast<int16_t>((raw[2] << 8) | raw[3]);
            out.az = static_cast<int16_t>((raw[4] << 8) | raw[5]);
            out.temp = static_cast<int16_t>((raw[6] << 8) | raw[7]);
            out.gx = static_cast<int16_t>((raw[8] << 8) | raw[9]);
            out.gy = static_cast<int16_t>((raw[10] << 8) | raw[11]);
            out.gz = static_cast<int16_t>((raw[12] << 8) | raw[13]);
            return true;
        }
    };

    // ================= BMP280 Driver (Barometer) =================
    template <typename I2cBus = I2c1Driver<>>
    class Bmp280
    {
        struct CalibData
        {
            uint16_t dig_T1, dig_P1;
            int16_t dig_T2, dig_T3;
            int16_t dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
        };

        static uint8_t dev_addr;
        static CalibData cal;

    public:
        struct Data
        {
            int32_t temp_c_x100; // อุณหภูมิหน่วย 0.01 °C (เช่น 2850 = 28.50 °C)
            uint32_t press_pa;   // ความกดอากาศหน่วย Pascal (เช่น 101325 Pa)
        };

        static bool init()
        {
            uint8_t id = 0;
            if (I2cBus::readReg(0x76, 0xD0, id) && (id == 0x58 || id == 0x60))
            {
                dev_addr = 0x76;
            }
            else if (I2cBus::readReg(0x77, 0xD0, id) && (id == 0x58 || id == 0x60))
            {
                dev_addr = 0x77;
            }
            else
            {
                return false;
            }

            uint8_t buf[24];
            if (!I2cBus::readBytes(dev_addr, 0x88, buf, 24))
                return false;

            cal.dig_T1 = static_cast<uint16_t>((buf[1] << 8) | buf[0]);
            cal.dig_T2 = static_cast<int16_t>((buf[3] << 8) | buf[2]);
            cal.dig_T3 = static_cast<int16_t>((buf[5] << 8) | buf[4]);
            cal.dig_P1 = static_cast<uint16_t>((buf[7] << 8) | buf[6]);
            cal.dig_P2 = static_cast<int16_t>((buf[9] << 8) | buf[8]);
            cal.dig_P3 = static_cast<int16_t>((buf[11] << 8) | buf[10]);
            cal.dig_P4 = static_cast<int16_t>((buf[13] << 8) | buf[12]);
            cal.dig_P5 = static_cast<int16_t>((buf[15] << 8) | buf[14]);
            cal.dig_P6 = static_cast<int16_t>((buf[17] << 8) | buf[16]);
            cal.dig_P7 = static_cast<int16_t>((buf[19] << 8) | buf[18]);
            cal.dig_P8 = static_cast<int16_t>((buf[21] << 8) | buf[20]);
            cal.dig_P9 = static_cast<int16_t>((buf[23] << 8) | buf[22]);

            // Normal mode, Temp oversampling x1, Press oversampling x4, IIR Filter coeff 4
            if (!I2cBus::writeReg(dev_addr, 0xF4, 0x2F))
                return false;
            if (!I2cBus::writeReg(dev_addr, 0xF5, 0x08))
                return false;
            return true;
        }

        static bool read(Data &out)
        {
            uint8_t d[6];
            if (!I2cBus::readBytes(dev_addr, 0xF7, d, 6))
                return false;

            int32_t adc_P = (static_cast<int32_t>(d[0]) << 12) | (static_cast<int32_t>(d[1]) << 4) | (d[2] >> 4);
            int32_t adc_T = (static_cast<int32_t>(d[3]) << 12) | (static_cast<int32_t>(d[4]) << 4) | (d[5] >> 4);

            // สูตรชดเชยอุณหภูมิมาตรฐาน Bosch
            int32_t v1 = ((((adc_T >> 3) - (static_cast<int32_t>(cal.dig_T1) << 1))) * static_cast<int32_t>(cal.dig_T2)) >> 11;
            int32_t v2 = (((((adc_T >> 4) - static_cast<int32_t>(cal.dig_T1)) * ((adc_T >> 4) - static_cast<int32_t>(cal.dig_T1))) >> 12) * static_cast<int32_t>(cal.dig_T3)) >> 14;
            int32_t t_fine = v1 + v2;
            out.temp_c_x100 = (t_fine * 5 + 128) >> 8;

            // สูตรชดเชยความกดอากาศมาตรฐาน Bosch (32-bit integer)
            int32_t p1 = (t_fine >> 1) - 64000;
            int32_t p2 = (((p1 >> 2) * (p1 >> 2)) >> 11) * static_cast<int32_t>(cal.dig_P6);
            p2 = p2 + ((p1 * static_cast<int32_t>(cal.dig_P5)) << 1);
            p2 = (p2 >> 2) + (static_cast<int32_t>(cal.dig_P4) << 16);
            p1 = (((cal.dig_P3 * (((p1 >> 2) * (p1 >> 2)) >> 13)) >> 3) + ((static_cast<int32_t>(cal.dig_P2) * p1) >> 1)) >> 18;
            p1 = (((32768 + p1)) * static_cast<int32_t>(cal.dig_P1)) >> 15;
            if (p1 == 0)
            {
                out.press_pa = 0;
                return false;
            }

            uint32_t p = (static_cast<uint32_t>((static_cast<int32_t>(1048576) - adc_P) - (p2 >> 12))) * 3125;
            p = (p < 0x80000000UL) ? ((p << 1) / static_cast<uint32_t>(p1)) : ((p / static_cast<uint32_t>(p1)) * 2);
            p1 = (static_cast<int32_t>(cal.dig_P9) * static_cast<int32_t>(((p >> 3) * (p >> 3)) >> 13)) >> 12;
            p2 = (static_cast<int32_t>(p >> 2) * static_cast<int32_t>(cal.dig_P8)) >> 13;
            out.press_pa = static_cast<uint32_t>(static_cast<int32_t>(p) + ((p1 + p2 + cal.dig_P7) >> 4));
            return true;
        }
    };
    // กำหนดค่าเริ่มต้นนอกคลาส (ยังอยู่ใน namespace TK ในไฟล์ I2C1.hpp)
    template <typename I2cBus>
    uint8_t Bmp280<I2cBus>::dev_addr = 0x76;

    template <typename I2cBus>
    typename Bmp280<I2cBus>::CalibData Bmp280<I2cBus>::cal{};
}