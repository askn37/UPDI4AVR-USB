/**
 * @file MCX2717A1.cpp
 * @author askn (K.Sato) multix.jp
 * @brief UPDI4AVR-USB is a program writer for the AVR series, which are UPDI/TPI
 *        type devices that connect via USB 2.0 Full-Speed. It also has VCP-UART
 *        transfer function. It only works when installed on the AVR-DU series.
 *        Recognized by standard drivers for Windows/macos/Linux and AVRDUDE>=7.2.
 * @version 1.35.50+
 * @date 2026-08-25
 * @copyright Copyright (c) 2026 askn37 at github.com
 * @link Product Potal : https://askn37.github.io/
 *         MIT License : https://askn37.github.io/LICENSE.html
 */

#include <avr/io.h>
#include <variant.h>
#include "../configuration.h"
#ifdef HAL_MCX2717A1
#include "../prototype.h"

namespace SYS {

  void setup (void) {

    /*
     * Before reaching this point,
     * `PORT<ALL>.PINCONFIG = PORT_ISC_INPUT_DISABLE_gc`
     * is already executed.
     *
     * VCP control: Initial values ​​are all open-drain.
     *
     * PGM control: Initial values ​​are all open-drain.
     * TCLK is changed to push-pull when in use.
     *
     * SW0 detection: Input negative logic.
     * Use CCL in conjunction to separate the falling edge and rising edge interrupts.
     * For the falling edge, use the CCL filter function to remove chattering noise.
     *
     * V-Target power control: output negative logic.
     */

    /* Output GPIO */
    VPORTD_DIR = 0b00110111;    /* 5:HVCP2 4:HVCP1 2:HVSL3 1:HVSL2 0:HVSL1 */

  #ifdef CONFIG_PGM_VPOWER_ENABLE
    vportRegister(PIN_PGM_VPOWER).DIR |= pinBitmask(PIN_PGM_VPOWER);
  #endif

    /* Pull-Up GPIO */
    /* Grouping consecutive lines that assign the same value results in shorter code. */
    pinControlRegister(PIN_VCP_TXD)      = PORT_PULLUPEN_bm;
    pinControlRegister(PIN_VCP_RXD)      = PORT_PULLUPEN_bm;
    pinControlRegister(PIN_PGM_TDAT)     = PORT_PULLUPEN_bm;
    pinControlRegister(PIN_PGM_TRST)     = PORT_PULLUPEN_bm | PORT_ISC_INPUT_DISABLE_gc;
    pinControlRegister(PIN_SYS_SW0)      = PORT_PULLUPEN_bm | PORT_ISC_FALLING_gc;
    pinControlRegister(PIN_SYS_LED0)     =                    PORT_ISC_INPUT_DISABLE_gc;
    pinControlRegister(PIN_HVC_CHGPUMP1) = PORT_INVEN_bm    | PORT_ISC_INPUT_DISABLE_gc;
    pinControlRegister(PIN_PGM_VPOWER)   = PORT_INVEN_bm    | PORT_ISC_INPUT_DISABLE_gc;
    pinControlRegister(PIN_PGM_VSENSE)   =                    PORT_ISC_INTDISABLE_gc;
    /* LED0=PF2 on the Curiosity Nano board uses negative logic. */
    /* Assume that LED1=PF3 is positive logic. */

    /* PORTx event generator */
    portRegister(PIN_VCP_RXD).EVGENCTRLA = pinPosition(PIN_VCP_RXD)         /* EVG0 */
                                         | pinPosition(PIN_VCP_TXD) << 4;   /* EVG1 */

    /*** Port Multiplexer ***/
    PORTMUX_TCAROUTEA     = PORTMUX_TCA0_PORTD_gc;          /* TCA0_WOn_ALT3 -> PORTD */

    /*** Event System ***/
    EVSYS_CHANNEL1        = EVSYS_CHANNEL_RTC_EVGEN1_gc;    /* 128Hz periodic. */
    EVSYS_CHANNEL2        = EVSYS_CHANNEL_CCL_LUT1_gc;      /* <- Indicator */
    EVSYS_CHANNEL3        = EVSYS_CHANNEL_CCL_LUT2_gc;      /* <- LED0 */
    EVSYS_CHANNEL4        = EVSYS_CHANNEL_PORTX_EVGEN0(PIN_VCP_RXD);  /* <- VRxD */
    EVSYS_CHANNEL5        = EVSYS_CHANNEL_PORTX_EVGEN1(PIN_VCP_TXD);  /* <- VTxD */

    EVSYS_USEREVSYSEVOUTF = EVSYS_USER_CHANNEL3_gc;         /* LED0 -> EVOUTF:PIN_PF2 */

    EVSYS_USERCCLLUT1A    = EVSYS_USER_CHANNEL4_gc;         /* <- VRxD */
    EVSYS_USERCCLLUT3A    = EVSYS_USER_CHANNEL4_gc;         /* <- VRxD */
    EVSYS_USERCCLLUT3B    = EVSYS_USER_CHANNEL5_gc;         /* <- VTxD */

    EVSYS_USERTCB1CAPT    = EVSYS_USER_CHANNEL2_gc;         /* TCB1_CAPT <- Strobe */
    EVSYS_USERTCB0COUNT   = EVSYS_USER_CHANNEL1_gc;         /* <- 128Hz */

    /*** CCL1 : VCP Indicator ***/
    CCL_TRUTH1    = CCL_TRUTH_0_bm | CCL_TRUTH_1_bm;
    CCL_LUT1CTRLB = CCL_INSEL0_USART0_gc                    /* <- UART_TX */
                  | CCL_INSEL1_EVENTA_gc;                   /* <- EVS_CH4 : VRxD */
    CCL_LUT1CTRLA = CCL_ENABLE_bm;

    /*** CCL3 : LED1 (PF3) generator ***/
    /* Do not turn on; 0, 3 */
    CCL_TRUTH3    = ~(CCL_TRUTH_0_bm | CCL_TRUTH_3_bm);
    CCL_LUT3CTRLC = CCL_INSEL2_TCB1_gc;                     /* <- TCB1_WO */
    CCL_LUT3CTRLB = CCL_INSEL1_EVENTB_gc                    /* <- EVS_CH5 : VTxD */
                  | CCL_INSEL0_EVENTA_gc;                   /* <- EVS_CH4 : VRxD */
    CCL_LUT3CTRLA = CCL_ENABLE_bm | CCL_OUTEN_bm;           /* -> PIN_PF3 */

    /*** CCL2 : LED0 (PF2:ORANGE) Heart-Beat generator ***/
    CCL_TRUTH2    = CCL_TRUTH_1_bm | CCL_TRUTH_2_bm;
    CCL_LUT2CTRLC = CCL_INSEL2_TCB1_gc;                     /* <- TCB1_WO */
    CCL_LUT2CTRLB = CCL_INSEL1_TCA0_gc                      /* <- TCA0_WO1 */
                  | CCL_INSEL0_TCB0_gc;                     /* <- TCB0_WO */
    CCL_LUT2CTRLA = CCL_ENABLE_bm;                          /* -> EVS_CH3 */

    /*** CCL enable ***/
    /* One of the CCL's is the LED output control. */
    CCL_CTRLA = CCL_ENABLE_bm;

    /*** TCA0 ***/
    /*
     * TCA0 is divided into 8-bit timers totaling 6-channels.
     *
     * WO0 : ISP Bit-banging
     * WO1 : LED0 Heart-beat (in combination with TCB0)
     * WO2 : UPDI Bit-banging
     * WO3 : reserved
     * WO4 : Charge-pump output-1 (negative)
     * WO5 : Charge-pump output-2 (positive)
     */
    TCA0_SPLIT_CTRLD = TCA_SPLIT_SPLITM_bm;
    TCA0_SPLIT_LCMP2 = F_CPU / 125000  / 2; /* TCA0_WO2 */
    TCA0_SPLIT_HCMP1 = F_CPU / HVC_CLK / 2; /* TCA0_WO4 */
    TCA0_SPLIT_HCMP2 = F_CPU / HVC_CLK / 2; /* TCA0_WO5 */
    TCA0_SPLIT_HPER = (F_CPU / HVC_CLK) - 1;

    /*** TCB0 ***/
    TCB0_CTRLB = TCB_CNTMODE_PWM8_gc;

    /*** TCB1 ***/
    /* TCB1 is used to control the LED1 blinking rate. */
    TCB1_CCMP   = TM_VCPBL;
    TCB1_EVCTRL = TCB_CAPTEI_bm;
    TCB1_CTRLB  = TCB_CNTMODE_SINGLE_gc;
    TCB1_CTRLA  = TCB_ENABLE_bm | TCB_CLKSEL_TCA0_gc;

    /*** PIT and RTC ***/
    /* EVG0 <- 1024Hz (32768/32) : EVG1 <- 128Hz (32768/256) */
    RTC_PITEVGENCTRLA = RTC_EVGEN0SEL_DIV32_gc | RTC_EVGEN1SEL_DIV256_gc;
    RTC_PITCTRLA = RTC_PITEN_bm;

    /* Drive a 1024Hz counter for RTC_CNT */
    RTC_CTRLA = RTC_RTCEN_bm | RTC_PRESCALER_DIV32_gc;

    /*** VUSB Bus-Powerd ***/
    /* If you are supplying 3V3 to the VUSB pad from an
       external power source, you can comment this out.*/
    SYSCFG_VUSBCTRL = SYSCFG_USBVREG_bm;

    /* Voltage measurements may initially return erroneous values. */
    setup_adc();
  }

  /*
   * We will measure the operating voltage.
   *
   * We assume that VTG/2 is input to the dedicated VSI pins (in this case,
   * PF4 and AIN20) and measured by MUXPOS. Since a 2.5V reference voltage
   * is applied to NEGPOS, the RESULT register should yield 5.0V=1023 and 3.3V=675.
   * We will take this measurement 8 times and take the average value.
   */
  void setup_adc (void) {
    CLKCTRL_MCLKTIMEBASE = F_CPU / 1000000.0;
    ADC0_CTRLA = ADC_ENABLE_bm;
    ADC0_CTRLB = ADC_PRESC_DIV8_gc;
    ADC0_CTRLC = ADC_REFSEL_2V500_gc;
    ADC0_CTRLE = 250; /* (SAMPDUR + 0.5) * fCLK_ADC sample duration */
    ADC0_CTRLF = ADC_SAMPNUM_ACC8_gc;
    ADC0_MUXPOS = ADC_MUXPOS_AIN20_gc;  /* ADC channel VSI(PF4/AIN20) <- VTG */
    loop_until_bit_is_clear(ADC0_STATUS, ADC_ADCBUSY_bp);
    ADC0_COMMAND = ADC_MODE_BURST_gc;
    get_vdd();
  }

  uint16_t get_vdd (void) {
    ADC0_COMMAND |= ADC_START_IMMEDIATE_gc;
    loop_until_bit_is_set(ADC0_INTFLAGS, ADC_SAMPRDY_bp);
    uint16_t _adc_reading = ADC0_RESULT;
    _adc_reading += (_adc_reading >> 2);
    _adc_reading -= (_adc_reading >> 8);
    _adc_reading >>= 1;
    return _adc_reading;
  }

};  /* SYS */

#endif

// end of code
