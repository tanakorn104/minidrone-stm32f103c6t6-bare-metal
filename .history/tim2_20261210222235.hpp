#pragma once
#include <cstdint>
#include "tkinit.hpp"

namespace TK
{
    template <uintptr_t wordAddr>
    struct TIM_CR1
    {
        using CEN  = rw_bits<wordAddr, 0, 1>;
        using ARPE = rw_bits<wordAddr, 7, 1>;
    };

    template <uintptr_t wordAddr>
    struct TIM_EGR
    {
        using UG = rw_bits<wordAddr, 0, 1>;
    };

    template <uintptr_t wordAddr>
    struct TIM_CCMR1
    {
        using CC1S  = rw_bits<wordAddr, 0, 2>;
        using OC1PE = rw_bits<wordAddr, 3, 1>;
        using OC1M  = rw_bits<wordAddr, 4, 3>;
        using CC2S  = rw_bits<wordAddr, 8, 2>;
        using OC2PE = rw_bits<wordAddr, 11, 1>;
        using OC2M  = rw_bits<wordAddr, 12, 3>;
    };

    template <uintptr_t wordAddr>
    struct TIM_CCMR2
    {
        using CC3S  = rw_bits<wordAddr, 0, 2>;
        using OC3PE = rw_bits<wordAddr, 3, 1>;
        using OC3M  = rw_bits<wordAddr, 4, 3>;
        using CC4S  = rw_bits<wordAddr, 8, 2>;
        using OC4PE = rw_bits<wordAddr, 11, 1>;
        using OC4M  = rw_bits<wordAddr, 12, 3>;
    };

    template <uintptr_t wordAddr>
    struct TIM_CCER
    {
        using CC1E = rw_bits<wordAddr, 0, 1>;
        using CC2E = rw_bits<wordAddr, 4, 1>;
        using CC3E = rw_bits<wordAddr, 8, 1>;
        using CC4E = rw_bits<wordAddr, 12, 1>;
    };

    template <uintptr_t wordAddr>
    struct TIM_16BIT_REG
    {
        using VALUE = rw_bits<wordAddr, 0, 16>;
    };

    template <uintptr_t BaseAddress>
    struct TIM2
    {
        using CR1   = TIM_CR1<BaseAddress + 0x00>;
        using EGR   = TIM_EGR<BaseAddress + 0x14>;
        using CCMR1 = TIM_CCMR1<BaseAddress + 0x18>;
        using CCMR2 = TIM_CCMR2<BaseAddress + 0x1C>;
        using CCER  = TIM_CCER<BaseAddress + 0x20>;
        using PSC   = TIM_16BIT_REG<BaseAddress + 0x28>;
        using ARR   = TIM_16BIT_REG<BaseAddress + 0x2C>;
        using CCR1  = TIM_16BIT_REG<BaseAddress + 0x34>;
        using CCR2  = TIM_16BIT_REG<BaseAddress + 0x38>;
        using CCR3  = TIM_16BIT_REG<BaseAddress + 0x3C>;
        using CCR4  = TIM_16BIT_REG<BaseAddress + 0x40>;
    };

    class QuadPwmDriver
    {
        using RCC   = TK::RCC<0x40021000>;
        using GPIOA = TK::GPIO<0x40010800>;
        using HW    = TK::TIM2<0x40000000>;

    public:
        static void init(uint16_t prescaler = 0, uint16_t autoReload = 255)
        {
            RCC::APB2ENR::IOPAEN::set(1);
            RCC::APB1ENR::TIM2EN::set(1);

            GPIOA::CRL::PIN0::set(0b1011);
            GPIOA::CRL::PIN1::set(0b1011);
            GPIOA::CRL::PIN2::set(0b1011);
            GPIOA::CRL::PIN3::set(0b1011);

            HW::PSC::VALUE::set(prescaler);
            HW::ARR::VALUE::set(autoReload);

            HW::CCMR1::CC1S::set(0b00);
            HW::CCMR1::OC1PE::set(1);
            HW::CCMR1::OC1M::set(0b110);

            HW::CCMR1::CC2S::set(0b00);
            HW::CCMR1::OC2PE::set(1);
            HW::CCMR1::OC2M::set(0b110);

            HW::CCMR2::CC3S::set(0b00);
            HW::CCMR2::OC3PE::set(1);
            HW::CCMR2::OC3M::set(0b110);

            HW::CCMR2::CC4S::set(0b00);
            HW::CCMR2::OC4PE::set(1);
            HW::CCMR2::OC4M::set(0b110);

            HW::CCER::CC1E::set(1);
            HW::CCER::CC2E::set(1);
            HW::CCER::CC3E::set(1);
            HW::CCER::CC4E::set(1);

            HW::CCR1::VALUE::set(0);
            HW::CCR2::VALUE::set(0);
            HW::CCR3::VALUE::set(0);
            HW::CCR4::VALUE::set(0);

            HW::CR1::ARPE::set(1);
            HW::EGR::UG::set(1);
            HW::CR1::CEN::set(1);
        }

        static void setDuty(uint16_t ch1, uint16_t ch2, uint16_t ch3, uint16_t ch4)
        {
            HW::CCR1::VALUE::set(ch1);
            HW::CCR2::VALUE::set(ch2);
            HW::CCR3::VALUE::set(ch3);
            HW::CCR4::VALUE::set(ch4);
        }
    };
}