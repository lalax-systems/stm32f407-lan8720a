#include <stdint.h>

#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830UL)
#define GPIOA_MODER (*(volatile uint32_t *)0x40020000UL)
#define GPIOA_OTYPER (*(volatile uint32_t *)0x40020004UL)
#define GPIOA_BSRR (*(volatile uint32_t *)0x40020018UL)

#define LED_D2 6u
#define LED_D3 7u

#define LED_BIT(pin) (1u << (pin))

extern uint32_t _estack;

void Default_Handler(void)
{
    for (;;) {
    }
}

void NMI_Handler(void) __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void) __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void) __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler")));

extern void Reset_Handler(void);

typedef void (*vector_t)(void);

__attribute__((section(".isr_vector"), used))
const vector_t g_pfnVectors[16 + 82] = {
    (vector_t)&_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0,
    0,
    0,
    0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,
    [16 ... 97] = Default_Handler,
};

static void delay(volatile uint32_t count)
{
    while (count--) {
        __asm__ volatile("nop");
    }
}

int main(void)
{
    RCC_AHB1ENR |= (1u << 0);
    (void)RCC_AHB1ENR;

    GPIOA_MODER &= ~((3u << (LED_D2 * 2)) | (3u << (LED_D3 * 2)));
    GPIOA_MODER |= (1u << (LED_D2 * 2)) | (1u << (LED_D3 * 2));
    GPIOA_OTYPER &= ~(LED_BIT(LED_D2) | LED_BIT(LED_D3));

    for (;;) {
        GPIOA_BSRR = (1u << (LED_D2 + 16)) | LED_BIT(LED_D3);
        delay(400000);

        GPIOA_BSRR = LED_BIT(LED_D2) | (1u << (LED_D3 + 16));
        delay(400000);
    }
}

void *memcpy(void *dst, const void *src, unsigned int n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n--) {
        *d++ = *s++;
    }
    return dst;
}

void *memset(void *dst, int c, unsigned int n)
{
    unsigned char *d = dst;
    while (n--) {
        *d++ = (unsigned char)c;
    }
    return dst;
}
