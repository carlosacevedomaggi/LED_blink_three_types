//*****************************************************************************
// Blink Blue LED 3 ways (SysTick, Timer0A, PWM)
//
// Replace the case value to test each case!!!
//
//*****************************************************************************

// -------- Standard C
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>


// -------- TivaWare device headers
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "inc/hw_timer.h"
#include "inc/hw_pwm.h"

// -------- DriverLib
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/uart.h"
#include "driverlib/interrupt.h"
#include "driverlib/systick.h"
#include "driverlib/timer.h"
#include "driverlib/pin_map.h"
#include "driverlib/pwm.h"
#include "utils/uartstdio.h"

// Optional LCD demo (won’t affect grading if disabled)
#include "ST7735.h"

// -------- FreeRTOS headers (not used in this lab, kept for project scaffolding)
// #include "FreeRTOS.h"
// #include "event_groups.h"
// #include "list.h"
// #include "task.h"
// #include "timers.h"
// #include "queue.h"
// #include "semphr.h"

// ===================== Lab parameterization =====================
#define BLINK_MS        500U          // required blink period: 500 ms
#define LED_PORT        GPIO_PORTF_BASE
#define LED_PIN         GPIO_PIN_2    // PF2 = blue LED

// Build exactly one case by selecting CASE_MODE = {1,2,3}
#define CASE_MODE       2             // 1=SysTick, 2=Timer0A, 3=PWM

// Optional: show text on LCD (set 1 to enable if your LCD is present)
#define USE_LCD_DEMO    0
// ===============================================================

uint32_t g_ui32SysClock;   // declaration only (assignment happens in main)

static inline void led_on(void){ GPIOPinWrite(LED_PORT, LED_PIN, LED_PIN); }
static inline void led_off(void){ GPIOPinWrite(LED_PORT, LED_PIN, 0); }
static inline void led_toggle(void){
    uint8_t v = GPIOPinRead(LED_PORT, LED_PIN);
    GPIOPinWrite(LED_PORT, LED_PIN, (v ^ LED_PIN));
}

static void ConfigureUART(void){
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    UARTClockSourceSet(UART0_BASE, UART_CLOCK_SYSTEM);
    UARTStdioConfig(0, 115200, SysCtlClockGet());
}

// ===================== CASE 1: SysTick (500 ms) =================
#if (CASE_MODE == 1)
static volatile uint32_t g_ms = 0;
void SysTick_Handler(void){
    // 1 ms system tick, toggle every BLINK_MS
    g_ms++;
    if(g_ms >= BLINK_MS){
        g_ms = 0;
        led_toggle();
    }
}
static void Case1_Init_SysTick(uint32_t sysclk_hz){
    // 1 ms tick
    SysTickDisable();
    SysTickPeriodSet(sysclk_hz/1000U);   // 1 ms tick
    SysTickIntEnable();
    SysTickEnable();
}
#endif

// ============== CASE 2: Timer0A periodic (500 ms) ===============
#if (CASE_MODE == 2)
static void Timer0A_Handler(void){
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    led_toggle();
}
static void Case2_Init_Timer0A(uint32_t sysclk_hz){
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0)){}
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    uint32_t load = (sysclk_hz/1000U)*BLINK_MS;   // ticks for 500 ms
    TimerLoadSet(TIMER0_BASE, TIMER_A, load-1);

    TimerIntDisable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    IntRegister(INT_TIMER0A, Timer0A_Handler);
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
    IntEnable(INT_TIMER0A);
    IntMasterEnable();

    TimerEnable(TIMER0_BASE, TIMER_A);
}
#endif

// ================== CASE 3: PWM to PF2 (500 ms) =================
#if (CASE_MODE == 3)
static void Case3_Init_PWM(uint32_t sysclk_hz){
    // Route PF2 to M1PWM6 and drive a 500 ms PWM period (2 Hz)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM1);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM1)){}
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)){}
    // PF2 as M1PWM6
    GPIOPinConfigure(GPIO_PF2_M1PWM6);
    GPIOPinTypePWM(GPIO_PORTF_BASE, GPIO_PIN_2);

    // Divide PWM clock for low-frequency resolution
    SysCtlPWMClockSet(SYSCTL_PWMDIV_64);
    uint32_t pwmclk = sysclk_hz / 64U;

    // Period = 500 ms -> freq = 2 Hz
    uint32_t period = pwmclk / (1000U/BLINK_MS * 2U); // 2 Hz when BLINK_MS=500
    if(period < 2) period = 2;

    PWMGenConfigure(PWM1_BASE, PWM_GEN_3, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
    PWMGenPeriodSet(PWM1_BASE, PWM_GEN_3, period);

    // 50% duty for equal on/off
    uint32_t pulse = period/2U;
    if(pulse == 0) pulse = 1;
    PWMPulseWidthSet(PWM1_BASE, PWM_OUT_6, pulse);

    PWMOutputState(PWM1_BASE, PWM_OUT_6_BIT, true);
    PWMGenEnable(PWM1_BASE, PWM_GEN_3);
}
#endif

// ============================== MAIN ============================
int main(void){
    // System clock to 80 MHz (PLL, 16 MHz crystal)
    SysCtlClockSet(SYSCTL_SYSDIV_2_5 | SYSCTL_USE_PLL |
                   SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);
    uint32_t sysclk = SysCtlClockGet();
    g_ui32SysClock = sysclk;                 // <— assignment moved here

    // UART console
    ConfigureUART();
    UARTprintf("\nLab01a start. SystemClock=%u Hz\n", sysclk);

    // LED GPIO (PF1=R, PF2=B, PF3=G)
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)){}
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
    // turn OFF all LEDs first (clear any previous state)
    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3, 0);

    // keep your helpers using PF2 (blue)
    GPIOPinTypeGPIOOutput(LED_PORT, LED_PIN);
    led_off();

#if USE_LCD_DEMO
    ST7735_InitR(INITR_REDTAB);
    DelayWait10ms(10);       // ~100ms
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetTextColor(ST7735_YELLOW);
    ST7735_Message(1, 1, "ECE485 Lab01a", 0);
    ST7735_Message(1, 2, "Mode:", CASE_MODE);
    ST7735_Message(1, 3, "Blink(ms):", BLINK_MS);
#endif

#if (CASE_MODE == 1)
    UARTprintf("Mode: SysTick, %u ms\n", BLINK_MS);
    Case1_Init_SysTick(sysclk);
#elif (CASE_MODE == 2)
    UARTprintf("Mode: Timer0A, %u ms\n", BLINK_MS);
    Case2_Init_Timer0A(sysclk);
#elif (CASE_MODE == 3)
    UARTprintf("Mode: PWM on PF2 (M1PWM6), %u ms period\n", BLINK_MS);
    Case3_Init_PWM(sysclk);
#else
# error "Set CASE_MODE to 1, 2, or 3"
#endif

    while(1){ /* idle */ }
}

// Optional busy-wait delay (not used by cases)
void DelayWait10ms(uint32_t n){
    while(n--){
        volatile uint32_t i;
        // crude ~10ms at 80MHz; adjust if you want
        for(i = 0; i < g_ui32SysClock/8000U; ++i){ __asm("nop"); }
    }
}
