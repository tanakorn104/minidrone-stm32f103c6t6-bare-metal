#pragma once
#include <cstdint>
#include "tkinit.hpp"

namespace TK
{
    template <uintptr_t wordAddr>
    struct USART1_SR
    {
        using PE   = rw_bits<wordAddr, 0, 1>;
        using FE   = rw_bits<wordAddr, 1, 1>;
        using NE   = rw_bits<wordAddr, 2, 1>;
        using ORE  = rw_bits<wordAddr, 3, 1>;
        using IDLE = rw_bits<wordAddr, 4, 1>;
        using RXNE = rw_bits<wordAddr, 5, 1>;
        using TC   = rw_bits<wordAddr, 6, 1>;
        using TXE  = rw_bits<wordAddr, 7, 1>;
        using LBD  = rw_bits<wordAddr, 8, 1>;
        using CTS  = rw_bits<wordAddr, 9, 1>;
    };

    template <uintptr_t wordAddr>
    struct USART1_BRR
    {
        using DIV_Fraction_Mantissa = rw_bits<wordAddr, 0, 16>;
    };

    template <uintptr_t wordAddr>
    struct USART_CR1
    {
        using SBK    = rw_bits<wordAddr, 0, 1>;
        using RWU    = rw_bits<wordAddr, 1, 1>;
        using RE     = rw_bits<wordAddr, 2, 1>;
        using TE     = rw_bits<wordAddr, 3, 1>;
        using IDLEIE = rw_bits<wordAddr, 4, 1>;
        using RXNEIE = rw_bits<wordAddr, 5, 1>;
        using TCIE   = rw_bits<wordAddr, 6, 1>;
        using TXEIE  = rw_bits<wordAddr, 7, 1>;
        using PEIE   = rw_bits<wordAddr, 8, 1>;
        using PS     = rw_bits<wordAddr, 9, 1>;
        using PCE    = rw_bits<wordAddr, 10, 1>;
        using WAKE   = rw_bits<wordAddr, 11, 1>;
        using M      = rw_bits<wordAddr, 12, 1>;
        using UE     = rw_bits<wordAddr, 13, 1>;
    };

    template <uintptr_t BaseAddress>
    struct USART1
    {
        using SR  = USART1_SR<BaseAddress + 0x00>;
        using BRR = USART1_BRR<BaseAddress + 0x08>;
        using CR1 = USART_CR1<BaseAddress + 0x0C>;

        static void writeDataRegister(uint8_t value)
        {
            *reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x04) = value;
        }

        static uint8_t readDataRegister()
        {
            return static_cast<uint8_t>(*reinterpret_cast<volatile uint32_t *>(BaseAddress + 0x04) & 0xFF);
        }
    };

    template <uint32_t f_clk = 8000000>
    class Usart1Driver
    {
        using RCC   = TK::RCC<0x40021000>;
        using GPIOA = TK::GPIO<0x40010800>;
        using HW    = TK::USART1<0x40013800>;

    public:
        template <uint32_t baud = 9600>
        static void init()
        {
            RCC::APB2ENR::IOPAEN::set(1);
            RCC::APB2ENR::USART1::set(1);

            // PA9 (TX): Alternate Function Push-Pull 2MHz (0b1010)
            GPIOA::CRH::PIN9::set(PinMode::AF_PushPull_2MHz);

            // PA10 (RX): Input Pull-Up (0b1000 + BSRR=1)
            GPIOA::CRH::PIN10::set(PinMode::Input_Pull);
            GPIOA::BSRR::PIN10::set(1);

            constexpr uint16_t brr = static_cast<uint16_t>((f_clk + (baud / 2)) / baud);
            HW::BRR::DIV_Fraction_Mantissa::set(brr);

            HW::CR1::TE::set(1);
            HW::CR1::RE::set(1);
            HW::CR1::UE::set(1);
        }

        static void write(uint8_t data)
        {
            while (!HW::SR::TXE::read())
            {
            }
            HW::writeDataRegister(data);
        }

        static void print(const char *str)
        {
            while (*str)
            {
                write(static_cast<uint8_t>(*str++));
            }
        }

        static void print(char c)
        {
            write(static_cast<uint8_t>(c));
        }

        static void print(uint32_t val)
        {
            char buf[10];
            int i = 0;
            if (val == 0)
            {
                print('0');
                return;
            }
            while (val > 0)
            {
                buf[i++] = static_cast<char>('0' + (val % 10));
                val /= 10;
            }
            while (i > 0)
            {
                print(buf[--i]);
            }
        }

        static void print(int32_t val)
        {
            if (val < 0)
            {
                print('-');
                print(static_cast<uint32_t>(-(val + 1)) + 1U);
                return;
            }
            print(static_cast<uint32_t>(val));
        }

        // รองรับ int / unsigned int ตรงๆ กันชนกันตอนส่ง int16_t บน arm-none-eabi-g++
        static void print(int val)          { print(static_cast<int32_t>(val)); }
        static void print(unsigned int val) { print(static_cast<uint32_t>(val)); }

        static bool read(uint8_t &out, uint32_t timeout = 1000)
        {
            while (!HW::SR::RXNE::read())
            {
                if (timeout == 0)
                {
                    return false;
                }
                --timeout;
            }
            out = HW::readDataRegister();
            return true;
        }
    };
}