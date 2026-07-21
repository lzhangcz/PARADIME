#ifndef PARADIME_STM32G4_REGISTERS_H
#define PARADIME_STM32G4_REGISTERS_H

#include <stdint.h>

/*
 * Minimal register definitions for the handful of peripherals this port
 * touches (RM0440). Deliberately not a vendor header: the port owns
 * exactly what it uses and nothing else.
 */
#define STM32G4_REGISTER(address) (*(volatile uint32_t *)(address))

/* Reset and clock control */
#define STM32G4_RCC_BASE               0x40021000U
#define STM32G4_RCC_AHB2ENR            STM32G4_REGISTER(STM32G4_RCC_BASE + 0x4CU)
#define STM32G4_RCC_APB1ENR1           STM32G4_REGISTER(STM32G4_RCC_BASE + 0x58U)
#define STM32G4_RCC_AHB2ENR_GPIOAEN    (1UL << 0)
#define STM32G4_RCC_AHB2ENR_GPIOCEN    (1UL << 2)
#define STM32G4_RCC_APB1ENR1_USART3EN  (1UL << 18)

/* General-purpose input/output (one register block per port) */
#define STM32G4_GPIOA_BASE       0x48000000U
#define STM32G4_GPIOC_BASE       0x48000800U
#define STM32G4_GPIO_MODER(base) STM32G4_REGISTER((base) + 0x00U)
#define STM32G4_GPIO_IDR(base)   STM32G4_REGISTER((base) + 0x10U)
#define STM32G4_GPIO_ODR(base)   STM32G4_REGISTER((base) + 0x14U)
#define STM32G4_GPIO_BSRR(base)  STM32G4_REGISTER((base) + 0x18U)
#define STM32G4_GPIO_AFRL(base)  STM32G4_REGISTER((base) + 0x20U)
#define STM32G4_GPIO_AFRH(base)  STM32G4_REGISTER((base) + 0x24U)

/* Universal synchronous/asynchronous receiver transmitter 3 (RM0440
 * Table 379). USART3 shares the register-block layout and the bit
 * positions used here with the low-power UART, so only the base address
 * and the clock-enable bit differ from an LPUART configuration. */
#define STM32G4_USART3_BASE     0x40004800U
#define STM32G4_USART3_CR1      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x00U)
#define STM32G4_USART3_BRR      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x0CU)
#define STM32G4_USART3_ISR      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x1CU)
#define STM32G4_USART3_ICR      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x20U)
#define STM32G4_USART3_RDR      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x24U)
#define STM32G4_USART3_TDR      STM32G4_REGISTER(STM32G4_USART3_BASE + 0x28U)
#define STM32G4_USART_CR1_UE    (1UL << 0)
#define STM32G4_USART_CR1_RE    (1UL << 2)
#define STM32G4_USART_CR1_TE    (1UL << 3)
#define STM32G4_USART_ISR_ORE   (1UL << 3)
#define STM32G4_USART_ISR_RXNE  (1UL << 5)
#define STM32G4_USART_ISR_TXE   (1UL << 7)
#define STM32G4_USART_ICR_ORECF (1UL << 3)

/* SysTick (Armv7-M core peripheral) */
#define STM32G4_SYSTICK_CSR           STM32G4_REGISTER(0xE000E010U)
#define STM32G4_SYSTICK_RVR           STM32G4_REGISTER(0xE000E014U)
#define STM32G4_SYSTICK_CVR           STM32G4_REGISTER(0xE000E018U)
#define STM32G4_SYSTICK_CSR_ENABLE    (1UL << 0)
#define STM32G4_SYSTICK_CSR_TICKINT   (1UL << 1)
#define STM32G4_SYSTICK_CSR_CLKSOURCE (1UL << 2)

/* Coprocessor access control (Armv7-M system control block) */
#define STM32G4_CPACR                       STM32G4_REGISTER(0xE000ED88U)
#define STM32G4_CPACR_FULL_ACCESS_CP10_CP11 (0xFUL << 20)

/* System clock at reset: the 16 MHz internal high-speed oscillator. */
#define STM32G4_RESET_CLOCK_HERTZ 16000000U

#endif /* PARADIME_STM32G4_REGISTERS_H */
