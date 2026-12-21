#pragma once
#include <cstdint>
#include "tkinit.hpp"
#include "spi.hpp"

namespace TK
{
    struct __attribute__((packed)) AnglePacket
    {
        uint8_t  header;      // 0xAA
        uint8_t  seq;
        int16_t  roll_cdeg;
        int16_t  pitch_cdeg;
        int16_t  yaw_cdps;
        uint16_t throttle;    // 0 - 1000
        uint8_t  flags;
    };

    struct __attribute__((packed)) TelemetryPacket
    {
        uint8_t  header;      // 0xBB
        uint8_t  seq_echo;
        int16_t  roll_cdeg;
        int16_t  pitch_cdeg;
        int16_t  yaw_cdps;
        uint16_t vbat_mv;
        uint8_t  status;
    };

    static_assert(sizeof(AnglePacket) == 11, "AnglePacket must be 11 bytes");
    static_assert(sizeof(TelemetryPacket) == 11, "TelemetryPacket must be 11 bytes");

    template <typename SPIx = SPI1>
    class NRF24
    {
    private:
        using RCC_Sys = RCC<0x40021000>;
        using PortA   = GPIO<0x40010800>;
        using PortB   = GPIO<0x40010C00>;

        static constexpr uint8_t CMD_R_REGISTER    = 0x00;
        static constexpr uint8_t CMD_W_REGISTER    = 0x20;
        static constexpr uint8_t CMD_R_RX_PL_WID   = 0x60;
        static constexpr uint8_t CMD_R_RX_PAYLOAD  = 0x61;
        static constexpr uint8_t CMD_W_ACK_PAYLOAD = 0xA8;
        static constexpr uint8_t CMD_FLUSH_TX      = 0xE1;
        static constexpr uint8_t CMD_FLUSH_RX      = 0xE2;
        static constexpr uint8_t CMD_ACTIVATE      = 0x50;
        static constexpr uint8_t CMD_NOP           = 0xFF;

        static constexpr uint8_t REG_CONFIG        = 0x00;
        static constexpr uint8_t REG_EN_AA         = 0x01;
        static constexpr uint8_t REG_EN_RXADDR     = 0x02;
        static constexpr uint8_t REG_SETUP_AW      = 0x03;
        static constexpr uint8_t REG_RF_CH         = 0x05;
        static constexpr uint8_t REG_RF_SETUP      = 0x06;
        static constexpr uint8_t REG_STATUS        = 0x07;
        static constexpr uint8_t REG_RX_ADDR_P1    = 0x0B;
        static constexpr uint8_t REG_DYNPD         = 0x1C;
        static constexpr uint8_t REG_FEATURE       = 0x1D;

        static constexpr uint8_t STATUS_RX_DR      = (1 << 6);
        static constexpr uint8_t STATUS_TX_DS      = (1 << 5);
        static constexpr uint8_t STATUS_MAX_RT     = (1 << 4);
        static constexpr uint8_t PIPE_NUM          = 1;

        static inline void csnLow()  { PortA::BRR::PIN4::set(1); }
        static inline void csnHigh() { PortA::BSRR::PIN4::set(1); }
        static inline void ceLow()   { PortB::BRR::PIN0::set(1); }
        static inline void ceHigh()  { PortB::BSRR::PIN0::set(1); }

        static void delayApproxMs(uint32_t ms)
        {
            for (volatile uint32_t i = 0; i < ms * 8000UL; ++i)
            {
                __asm__("nop");
            }
        }

        static void writeReg(uint8_t reg, uint8_t val)
        {
            csnLow();
            SPIx::transfer(CMD_W_REGISTER | (reg & 0x1F));
            SPIx::transfer(val);
            SPIx::waitBusy();
            csnHigh();
        }

        static void writeRegMulti(uint8_t reg, const uint8_t* data, uint8_t len)
        {
            csnLow();
            SPIx::transfer(CMD_W_REGISTER | (reg & 0x1F));
            for (uint8_t i = 0; i < len; ++i)
            {
                SPIx::transfer(data[i]);
            }
            SPIx::waitBusy();
            csnHigh();
        }

        static void sendCmd(uint8_t cmd)
        {
            csnLow();
            SPIx::transfer(cmd);
            SPIx::waitBusy();
            csnHigh();
        }

        static void unlockFeatures()
        {
            csnLow();
            SPIx::transfer(CMD_ACTIVATE);
            SPIx::transfer(0x73);
            SPIx::waitBusy();
            csnHigh();
        }

    public:
        static inline bool irqAsserted()
        {
            return PortB::IDR::PIN1::read() == 0;
        }

        static uint8_t readReg(uint8_t reg)
        {
            csnLow();
            SPIx::transfer(CMD_R_REGISTER | (reg & 0x1F));
            uint8_t val = SPIx::transfer(CMD_NOP);
            SPIx::waitBusy();
            csnHigh();
            return val;
        }

        static uint8_t getStatus()
        {
            csnLow();
            uint8_t status = SPIx::transfer(CMD_NOP);
            SPIx::waitBusy();
            csnHigh();
            return status;
        }

        static uint8_t readPayloadWidth()
        {
            csnLow();
            SPIx::transfer(CMD_R_RX_PL_WID);
            uint8_t width = SPIx::transfer(CMD_NOP);
            SPIx::waitBusy();
            csnHigh();
            return width;
        }

        static void writeAckPayload(const TelemetryPacket& pkt, uint8_t pipe = PIPE_NUM)
        {
            sendCmd(CMD_FLUSH_TX);
            const uint8_t* raw = reinterpret_cast<const uint8_t*>(&pkt);
            csnLow();
            SPIx::transfer(CMD_W_ACK_PAYLOAD | (pipe & 0x07));
            for (uint8_t i = 0; i < sizeof(TelemetryPacket); ++i)
            {
                SPIx::transfer(raw[i]);
            }
            SPIx::waitBusy();
            csnHigh();
        }

        static void init()
        {
            RCC_Sys::APB2ENR::IOPAEN::set(1);
            RCC_Sys::APB2ENR::IOPBEN::set(1);

            PortA::CRL::PIN4::set(PortA::Mode::PushPull_50MHz); // PA4: CSN
            PortB::CRL::PIN0::set(PortB::Mode::PushPull_50MHz); // PB0: CE
            PortB::CRL::PIN1::set(PortB::Mode::Input_Pull);     // PB1: IRQ
            PortB::BSRR::PIN1::set(1);                          // Pull-up PB1

            ceLow();
            csnHigh();
            SPIx::initMaster();
            delayApproxMs(5);

            const uint8_t rxAddr[5] = { 0x44, 0x52, 0x4E, 0x30, 0x31 }; // "DRN01"

            writeReg(REG_CONFIG, 0x0F);                       // EN_CRC=1, CRCO=1 (16-bit), PWR_UP=1, PRIM_RX=1
            writeReg(REG_EN_AA, (1 << PIPE_NUM));             // Auto-ACK on Pipe 1
            writeReg(REG_EN_RXADDR, (1 << PIPE_NUM));         // Enable Pipe 1
            writeReg(REG_SETUP_AW, 0x03);                     // 5-byte address
            writeReg(REG_RF_CH, 76);                          // Channel 76 (2476 MHz)
            writeReg(REG_RF_SETUP, 0x26);                     // 250 kbps, 0 dBm
            writeRegMulti(REG_RX_ADDR_P1, rxAddr, 5);         // "DRN01"

            unlockFeatures();
            writeReg(REG_FEATURE, (1 << 2) | (1 << 1));       // EN_DPL=1, EN_ACK_PAY=1
            writeReg(REG_DYNPD, (1 << PIPE_NUM));             // DPL_P1=1

            writeReg(REG_STATUS, STATUS_RX_DR | STATUS_TX_DS | STATUS_MAX_RT);
            sendCmd(CMD_FLUSH_RX);
            sendCmd(CMD_FLUSH_TX);

            TelemetryPacket initialTel{};
            initialTel.header = 0xBB;
            writeAckPayload(initialTel, PIPE_NUM);

            ceHigh();
            delayApproxMs(2);
        }

        static bool readPacket(AnglePacket& out)
        {
            if (!irqAsserted())
            {
                return false;
            }

            uint8_t status = getStatus();
            if (!(status & STATUS_RX_DR))
            {
                if (status & (STATUS_TX_DS | STATUS_MAX_RT))
                {
                    writeReg(REG_STATUS, STATUS_TX_DS | STATUS_MAX_RT);
                }
                return false;
            }

            uint8_t width = readPayloadWidth();
            if (width > 32)
            {
                sendCmd(CMD_FLUSH_RX);
                writeReg(REG_STATUS, STATUS_RX_DR);
                return false;
            }

            if (width == sizeof(AnglePacket))
            {
                uint8_t* raw = reinterpret_cast<uint8_t*>(&out);
                csnLow();
                SPIx::transfer(CMD_R_RX_PAYLOAD);
                for (uint8_t i = 0; i < sizeof(AnglePacket); ++i)
                {
                    raw[i] = SPIx::transfer(CMD_NOP);
                }
                SPIx::waitBusy();
                csnHigh();

                writeReg(REG_STATUS, STATUS_RX_DR | STATUS_TX_DS);
                return (out.header == 0xAA);
            }

            sendCmd(CMD_FLUSH_RX);
            writeReg(REG_STATUS, STATUS_RX_DR);
            return false;
        }
    };
}