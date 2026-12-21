#include <cstdint>
#include "tkinit.hpp"
#include "usart1.hpp"
#include "tim2.hpp"
#include "I2C1.hpp"
#include "nrf24.hpp"

extern "C"
{
    void Reset_Handler(void);

    __attribute__((used, section(".vector_table"))) void (*const vector_table[])(void) = {
        (void (*)(void))0x20002800,
        Reset_Handler};
}

uint16_t percentToDuty(uint8_t percent, uint16_t maxArr)
{
    if (percent >= 100)
    {
        return maxArr + 1;
    }
    return static_cast<uint16_t>((static_cast<uint32_t>(percent) * (maxArr + 1)) / 100);
}

void delay_ms(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 1000; i++)
        ;
}

void Reset_Handler(void)
{
    constexpr uint16_t pwmPrescaler = 0;
    constexpr uint16_t pwmAutoReload = 255;

    using Serial = TK::Usart1Driver<8000000>;
    using Motors = TK::QuadPwmDriver;
    using I2C1 = TK::I2c1Driver<8000000>; // เปลี่ยนเป็น 36000000 ถ้ารัน PLL 72 MHz
    using IMU = TK::Mpu6050<I2C1>;
    using BARO = TK::Bmp280<I2C1>;

    Serial::init<9600>();
    Motors::init(pwmPrescaler, pwmAutoReload);
    Motors::setDuty(0, 0, 0, 0);
    I2C1::init<100000>(); // ตั้งบัส I2C ที่ 100 kHz (หรือใส่ 400000 สำหรับ 400 kHz)

    TK::NRF24<>::init();
    TK::AnglePacket rxPkt{};
    TK::TelemetryPacket txPkt{};
    txPkt.header = 0xBB;

    if (!IMU::init())
        Serial::print("MPU6050 Error!\r\n");
    if (!BARO::init())
        Serial::print("BMP280 Error!\r\n");

    IMU::RawData imu{};
    BARO::Data baro{};
    Serial::print("TIM2 PWM Ready (0-5)\r\n");

    uint8_t rxByte = 0;

    while (true)
    {
        uint8_t command = Serial::read(rxByte, 500);
        Serial::write(command);
        Serial::print("\r\n");

        if (command == true && rxByte >= '0' && rxByte <= '5')
        {
            uint8_t throttlePercent = static_cast<uint8_t>((rxByte - '0') * 10);
            uint16_t dutyValue = percentToDuty(throttlePercent, pwmAutoReload);
            Motors::setDuty(dutyValue, dutyValue, dutyValue, dutyValue);
        }
        if (IMU::readRaw(imu))
        {
            Serial::print("ACC: ");
            Serial::print(imu.ax);
            Serial::print(", ");
            Serial::print(imu.ay);
            Serial::print(", ");
            Serial::print(imu.az);

            Serial::print(" | GYR: ");
            Serial::print(imu.gx);
            Serial::print(", ");
            Serial::print(imu.gy);
            Serial::print(", ");
            Serial::print(imu.gz);
            txPkt.roll_cdeg = imu.ax;
            txPkt.pitch_cdeg = imu.ay;
            txPkt.yaw_cdps = imu.az;
        }

        if (BARO::read(baro))
        {
            int32_t t = baro.temp_c_x100;
            Serial::print(" | T: ");
            if (t < 0)
            {
                Serial::print('-');
                t = -t;
            }
            Serial::print(t / 100);
            Serial::print('.');
            if ((t % 100) < 10)
                Serial::print('0');
            Serial::print(t % 100);

            Serial::print("C | P: ");
            Serial::print(baro.press_pa);
            Serial::print(" Pa");
        }

        if (TK::NRF24<>::readPacket(rxPkt))
        {
            txPkt.header = 0xBB;
            txPkt.seq_echo = rxPkt.seq;
            txPkt.vbat_mv = 4000;
            txPkt.status = 1;

            TK::NRF24<>::writeAckPayload(txPkt);

            Serial::print("SEQ: ");
            Serial::print(rxPkt.seq);

            Serial::print(" | R: ");
            Serial::print(rxPkt.roll_cdeg);

            Serial::print(" | P: ");
            Serial::print(rxPkt.pitch_cdeg);

            Serial::print(" | Y: ");
            Serial::print(rxPkt.yaw_cdps);

            Serial::print(" | THR: ");
            Serial::print(rxPkt.throttle);

            Serial::print(" | FLG: ");
            Serial::print(rxPkt.flags);

            Serial::print("\r\n");
        }
    }
}