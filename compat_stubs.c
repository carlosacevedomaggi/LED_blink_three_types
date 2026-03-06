#include <stdint.h>
#include "TM4C123.h" // Device header defines __FPU_PRESENT, IRQn_Type, and pulls in core_cm4.h

// Minimal interrupt controller stubs to satisfy unresolved references from driverlib objects
// These are no-ops for this lab (no interrupts are used).
void IntRegister(uint32_t ui32Interrupt, void (*pfnHandler)(void)) {
	(void)ui32Interrupt;
	(void)pfnHandler;
}

void IntUnregister(uint32_t ui32Interrupt) {
	(void)ui32Interrupt;
}

void IntEnable(uint32_t ui32Interrupt) {
	(void)ui32Interrupt;
}

void IntDisable(uint32_t ui32Interrupt) {
	(void)ui32Interrupt;
}

// CPU wait-for-interrupt primitive used by some driverlib routines
void CPUwfi(void) {
	__WFI();
}
