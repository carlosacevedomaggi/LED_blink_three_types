#include <stdint.h>

// ArmClang-friendly implementations of the driverlib CPU* helpers

// Return previous PRIMASK and disable IRQs
uint32_t CPUcpsid(void) {
    uint32_t primask;
    __asm volatile ("MRS %0, PRIMASK\n"
                    "CPSID i"
                    : "=r"(primask) :: "memory");
    return primask;
}

// Return previous PRIMASK and enable IRQs
uint32_t CPUcpsie(void) {
    uint32_t primask;
    __asm volatile ("MRS %0, PRIMASK\n"
                    "CPSIE i"
                    : "=r"(primask) :: "memory");
    return primask;
}

// Wait For Interrupt
void CPUwfi(void) {
    __asm volatile ("WFI");
}

// Set BASEPRI to 'basePri' (nonzero masks priorities numerically >= basePri)
void CPUbasepriSet(uint32_t basePri) {
    __asm volatile ("MSR BASEPRI, %0" :: "r"(basePri) : "memory");
}

// Read BASEPRI
uint32_t CPUbasepriGet(void) {
    uint32_t v;
    __asm volatile ("MRS %0, BASEPRI" : "=r"(v));
    return v;
}
