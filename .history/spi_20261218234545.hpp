#pragma once
#include <cstdint>
#include "tkinit.hpp" // เปลี่ยนชื่อไฟล์ให้ตรงกับไฟล์ tkinit ของคุณ

namespace TK
{
    template <uintptr_t wordAddr>
    struct SPI_CR1
    {
        using CPHA     = rw_bits<wordAddr, 0, 1>;
        using CPOL     = rw_bits<wordAddr, 1, 1>;
        using MSTR     = rw_bits<wordAddr, 2, 1>;
        using BR       = rw_bits<wordAddr, 3, 3>;
        using SPE      = rw_bits<wordAddr, 6, 1>;
        using LSBFIRST = rw_bits<wordAddr, 7, 1>;
        using SSI      = rw_bits<wordAddr, 8, 1>;
        using SSM      = rw_bits<wordAddr, 9, 1>;
        using RXONLY   = rw_bits<wordAddr, 10, 1>;
        using DFF      = rw_bits<wordAddr, 11, 1>;
        using CRCNEXT  = rw_bits<wordAddr, 12, 1>;
        using CRCEN    = rw_bits<wordAddr, 13, 1>;
        using BIDIOE   = rw_bits<wordAddr, 14, 1>;
        using BIDIMODE = rw_bits<wordAddr, 15, 1>;
    };

    template <uintptr_t wordAddr>
    struct SPI_CR2
    {
        using RXDMAEN = rw_bits<wordAddr, 0, 1>;
        using TXDMAEN = rw_bits<wordAddr, 1, 1>;
        using SSOE    = rw_bits<wordAddr, 2, 1>;
        using ERRIE   = rw_bits<wordAddr, 5, 1>;
        using RXNEIE  = rw_bits<wordAddr, 6, 1>;
        using TXEIE   = rw_bits<wordAddr, 7, 1>;
    };

    template <uintptr_t wordAddr>
    struct SPI_SR
    {
        using RXNE   = rw_bits<wordAddr, 0, 1>;
        using TXE    = rw_bits<wordAddr, 1, 1>;
        using CHSIDE = rw_bits<wordAddr, 2, 1>;
        using UDR    = rw_bits<wordAddr, 3, 1>;
        using CRCERR = rw_Atomic_bits<wordAddr, 4, 1>;
        using MODF   = rw_bits<wordAddr, 5, 1>;
        using OVR    = rw_bits<wordAddr, 6, 1>;
        using BSY    = rw_bits<wordAddr, 7, 1>;
    };

    template <uintptr_t BaseAddress>
    struct SPI
    {
        using CR1_Reg = Register<BaseAddress + 0x00, uint32_t>;
        using CR2_Reg = Register<BaseAddress + 0x04, uint32_t>;
        using DR      = Register<BaseAddress + 0x0C, uint32_t>;

        using CR1     = SPI_CR1<BaseAddress + 0x00>;
        using CR2     = SPI_CR2<BaseAddress + 0x04>;
        using SR      = SPI_SR<BaseAddress + 0x08>;

        static void initMaster()
        {
            using RCC_Sys = RCC<0x40021000>;
            using PortA   = GPIO<0x40010800>;

            RCC_Sys::APB2ENR::AFIOEN::set(1);
            RCC_Sys::APB2ENR::IOPAEN::set(1);
            RCC_Sys::APB2ENR::SPI1EN::set(1);

            PortA::CRL::PIN5::set(PortA::Mode::AF_PushPull_50MHz); // PA5: SCK
            PortA::CRL::PIN6::set(PortA::Mode::Input_Floating);    // PA6: MISO
            PortA::CRL::PIN7::set(PortA::Mode::AF_PushPull_50MHz); // PA7: MOSI

            CR1_Reg::writeWord(0);
            CR2_Reg::writeWord(0);

            CR1::BIDIMODE::set(0);
            CR1::BIDIOE::set(0);
            CR1::CRCEN::set(0);
            CR1::CRCNEXT::set(0);
            CR1::DFF::set(0);
            CR1::RXONLY::set(0);
            CR1::SSM::set(1);
            CR1::SSI::set(1);
            CR1::LSBFIRST::set(0);
            CR1::BR::set(3);       // PCLK2 / 16 (4.5 MHz @ 72 MHz)
            CR1::MSTR::set(1);
            CR1::CPOL::set(0);     // Mode 0
            CR1::CPHA::set(0);     // Mode 0
            CR1::SPE::set(1);
        }

        static inline uint8_t transfer(uint8_t data)
        {
            while (SR::TXE::read() == 0);
            DR::writeWord(data);
            while (SR::RXNE::read() == 0);
            return static_cast<uint8_t>(DR::readWord());
        }

        static inline void waitBusy()
        {
            while (SR::BSY::read() == 1);
        }
    };

    using SPI1 = SPI<0x40013000>;
}