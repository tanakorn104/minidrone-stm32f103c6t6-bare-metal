#pragma once
#include <cstdint>

namespace TK
{
    template <uintptr_t wordAddr, typename wordtype = uint32_t>
    struct Register  // ใช้กับ register ที่มี rc_r ได้ เอาไป extend
    {
        static inline volatile wordtype *reg()
        {
            return reinterpret_cast<volatile wordtype *>(wordAddr);
        }

        static inline wordtype readWord()
        {
            return *reg();
        }

        static inline void writeWord(wordtype value)
        {
            *reg() = value;
        }
    };

    template <uintptr_t wordstart, int bit_offset, int n_of_bit = 1, typename wordtype = uint32_t>
    struct RegisterBits
    {
        static constexpr wordtype mask = static_cast<wordtype>(((1ULL << n_of_bit) - 1) << bit_offset);

        struct bit_base
        {
            static inline volatile wordtype *reg()
            {
                return reinterpret_cast<volatile wordtype *>(wordstart);
            }

            static inline wordtype read()
            {
                return (*reg() & mask) >> bit_offset;
            }

            static inline wordtype readFrom(wordtype snapshot)
            {
                return (snapshot & mask) >> bit_offset;
            }

            static inline bool isEqual(wordtype value)
            {
                return read() == value;
            }
        };

        struct rw_bits : bit_base // ใช้สำหรับอ่านแบบ rmw
        {
            using bit_base::reg;

            static inline void set(wordtype value)
            {
                volatile wordtype *word = reg();
                *word = (*word & ~mask) | ((value << bit_offset) & mask);
            }
        };

        struct rw_Atomic_bits : bit_base // ใช้กับ rc_w0, rc_w1, read only, write only
        {
            using bit_base::reg;

            static inline void set(wordtype value)
            {
                *reg() = static_cast<wordtype>((value << bit_offset) & mask);
            }

            static inline void setInvsr(wordtype value)
            {
                *reg() = static_cast<wordtype>(((value << bit_offset) & mask) | ~mask);
            }
        };
    };

    template <uintptr_t wordstart, int bit_offset, int n_of_bit = 1, typename wordtype = uint32_t>
    using rw_bits = typename RegisterBits<wordstart, bit_offset, n_of_bit, wordtype>::rw_bits;

    template <uintptr_t wordstart, int bit_offset, int n_of_bit = 1, typename wordtype = uint32_t>
    using rw_Atomic_bits = typename RegisterBits<wordstart, bit_offset, n_of_bit, wordtype>::rw_Atomic_bits;

    // ================= ค่าคงที่สำหรับตั้งโหมดขา GPIO (CNF[1:0] : MODE[1:0]) =================
    struct PinMode
    {
        // 1. โหมดรับสัญญาณ (Input: MODE = 00)
        static constexpr uint32_t Analog             = 0x0; // 0b0000 : อ่านค่า ADC
        static constexpr uint32_t Input_Floating     = 0x4; // 0b0100 : อินพุตลอย (ค่าเริ่มต้นหลัง Reset)
        static constexpr uint32_t Input_Pull         = 0x8; // 0b1000 : อินพุต Pull-Up / Pull-Down (คุมทิศทางผ่าน ODR)

        // 2. โหมดเอาต์พุตทั่วไป (General Purpose Push-Pull: CNF = 00)
        static constexpr uint32_t PushPull_10MHz     = 0x1; // 0b0001
        static constexpr uint32_t PushPull_2MHz      = 0x2; // 0b0010
        static constexpr uint32_t PushPull_50MHz     = 0x3; // 0b0011
        static constexpr uint32_t PushPull           = PushPull_50MHz; // ชื่อย่อ (ค่าเริ่มต้น 50MHz)

        // 3. โหมดเอาต์พุต Open-Drain (General Purpose Open-Drain: CNF = 01)
        static constexpr uint32_t OpenDrain_10MHz    = 0x5; // 0b0101
        static constexpr uint32_t OpenDrain_2MHz     = 0x6; // 0b0110
        static constexpr uint32_t OpenDrain_50MHz    = 0x7; // 0b0111
        static constexpr uint32_t OpenDrain          = OpenDrain_50MHz; // ชื่อย่อ

        // 4. โหมดฮาร์ดแวร์ภายใน Push-Pull (UART TX, SPI, PWM Timer: CNF = 10)
        static constexpr uint32_t AF_PushPull_10MHz  = 0x9; // 0b1001
        static constexpr uint32_t AF_PushPull_2MHz   = 0xA; // 0b1010
        static constexpr uint32_t AF_PushPull_50MHz  = 0xB; // 0b1011
        static constexpr uint32_t AF_PushPull        = AF_PushPull_50MHz; // ชื่อย่อ

        // 5. โหมดฮาร์ดแวร์ภายใน Open-Drain (I2C SDA/SCL: CNF = 11)
        static constexpr uint32_t AF_OpenDrain_10MHz = 0xD; // 0b1101
        static constexpr uint32_t AF_OpenDrain_2MHz  = 0xE; // 0b1110
        static constexpr uint32_t AF_OpenDrain_50MHz = 0xF; // 0b1111
        static constexpr uint32_t AF_OpenDrain       = AF_OpenDrain_50MHz; // ชื่อย่อ
    };

    template <uintptr_t wordAddr>
    struct RCC_APB1ENR
    {
        using TIM2EN   = rw_bits<wordAddr, 0, 1>;
        using TIM3EN   = rw_bits<wordAddr, 1, 1>;
        using TIM4EN   = rw_bits<wordAddr, 2, 1>;
        using TIM5EN   = rw_bits<wordAddr, 3, 1>;
        using TIM6EN   = rw_bits<wordAddr, 4, 1>;
        using TIM7EN   = rw_bits<wordAddr, 5, 1>;
        using TIM12EN  = rw_bits<wordAddr, 6, 1>;
        using TIM13EN  = rw_bits<wordAddr, 7, 1>;
        using TIM14EN  = rw_bits<wordAddr, 8, 1>;
        using WWDGEN   = rw_bits<wordAddr, 11, 1>;
        using SPI2EN   = rw_bits<wordAddr, 14, 1>;
        using SPI3EN   = rw_bits<wordAddr, 15, 1>;
        using USART2EN = rw_bits<wordAddr, 17, 1>;
        using USART3EN = rw_bits<wordAddr, 18, 1>;
        using UART4EN  = rw_bits<wordAddr, 19, 1>;
        using UART5EN  = rw_bits<wordAddr, 20, 1>;
        using I2C1EN   = rw_bits<wordAddr, 21, 1>;
        using I2C2EN   = rw_bits<wordAddr, 22, 1>;
        using USBEN    = rw_bits<wordAddr, 23, 1>;
        using CANEN    = rw_bits<wordAddr, 25, 1>;
        using BKPEN    = rw_bits<wordAddr, 27, 1>;
        using PWREN    = rw_bits<wordAddr, 28, 1>;
        using DACEN    = rw_bits<wordAddr, 29, 1>;
    };

    template <uintptr_t wordAddr>
    struct RCC_APB2ENR
    {
        using AFIOEN = rw_bits<wordAddr, 0, 1>;
        using IOPAEN = rw_bits<wordAddr, 2, 1>;
        using IOPBEN = rw_bits<wordAddr, 3, 1>;
        using IOPCEN = rw_bits<wordAddr, 4, 1>;
        using ADC1   = rw_bits<wordAddr, 9, 1>;
        using ADC2   = rw_bits<wordAddr, 10, 1>;
        using SPI1EN = rw_bits<wordAddr, 12, 1>;
        using USART1 = rw_bits<wordAddr, 14, 1>;
    };

    template <uintptr_t wordAddr>
    struct RCC
    {
        using APB2ENR = RCC_APB2ENR<wordAddr + 0x18>;
        using APB1ENR = RCC_APB1ENR<wordAddr + 0x1C>;
    };

    template <uintptr_t wordstart>
    struct GPIO_pinsL_mode
    {
        using PIN0 = rw_bits<wordstart, 0, 4>;
        using PIN1 = rw_bits<wordstart, 4, 4>;
        using PIN2 = rw_bits<wordstart, 8, 4>;
        using PIN3 = rw_bits<wordstart, 12, 4>;
        using PIN4 = rw_bits<wordstart, 16, 4>;
        using PIN5 = rw_bits<wordstart, 20, 4>;
        using PIN6 = rw_bits<wordstart, 24, 4>;
        using PIN7 = rw_bits<wordstart, 28, 4>;
    };

    template <uintptr_t wordstart>
    struct GPIO_pinsH_mode
    {
        using PIN8  = rw_bits<wordstart, 0, 4>;
        using PIN9  = rw_bits<wordstart, 4, 4>;
        using PIN10 = rw_bits<wordstart, 8, 4>;
        using PIN11 = rw_bits<wordstart, 12, 4>;
        using PIN12 = rw_bits<wordstart, 16, 4>;
        using PIN13 = rw_bits<wordstart, 20, 4>;
        using PIN14 = rw_bits<wordstart, 24, 4>;
        using PIN15 = rw_bits<wordstart, 28, 4>;
    };

    template <uintptr_t wordstart, template <uintptr_t, int, int, typename = uint32_t> class Policy>
    struct GPIO_pins_all
    {
        using PIN0  = Policy<wordstart, 0, 1>;
        using PIN1  = Policy<wordstart, 1, 1>;
        using PIN2  = Policy<wordstart, 2, 1>;
        using PIN3  = Policy<wordstart, 3, 1>;
        using PIN4  = Policy<wordstart, 4, 1>;
        using PIN5  = Policy<wordstart, 5, 1>;
        using PIN6  = Policy<wordstart, 6, 1>;
        using PIN7  = Policy<wordstart, 7, 1>;
        using PIN8  = Policy<wordstart, 8, 1>;
        using PIN9  = Policy<wordstart, 9, 1>;
        using PIN10 = Policy<wordstart, 10, 1>;
        using PIN11 = Policy<wordstart, 11, 1>;
        using PIN12 = Policy<wordstart, 12, 1>;
        using PIN13 = Policy<wordstart, 13, 1>;
        using PIN14 = Policy<wordstart, 14, 1>;
        using PIN15 = Policy<wordstart, 15, 1>;
    };

    template <uintptr_t BaseAddress>
    struct GPIO
    {
        using Mode = PinMode; // เรียกใช้โหมดผ่าน GPIOx::Mode::... ได้ทันที
        using CRL  = GPIO_pinsL_mode<BaseAddress>;
        using CRH  = GPIO_pinsH_mode<BaseAddress + 0x04>;
        using IDR  = GPIO_pins_all<BaseAddress + 0x08, rw_bits>;
        using ODR  = GPIO_pins_all<BaseAddress + 0x0C, rw_bits>;
        using BSRR = GPIO_pins_all<BaseAddress + 0x10, rw_Atomic_bits>;
        using BRR  = GPIO_pins_all<BaseAddress + 0x14, rw_Atomic_bits>;
    };
}