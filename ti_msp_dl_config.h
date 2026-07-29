/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G350X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G350X
#define CONFIG_MSPM0G3507

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)



#define CPUCLK_FREQ                                                     80000000
/* Defines for SYSPLL_ERR_01 Workaround */
/* Represent 1.000 as 1000 */
#define FLOAT_TO_INT_SCALE                                               (1000U)
#define FCC_EXPECTED_RATIO                                                  2500
#define FCC_UPPER_BOUND                       (FCC_EXPECTED_RATIO * (1 + 0.003))
#define FCC_LOWER_BOUND                       (FCC_EXPECTED_RATIO * (1 - 0.003))

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);


/* Defines for Motor */
#define Motor_INST                                                         TIMA1
#define Motor_INST_IRQHandler                                   TIMA1_IRQHandler
#define Motor_INST_INT_IRQN                                     (TIMA1_INT_IRQn)
#define Motor_INST_CLK_FREQ                                             10000000
/* GPIO defines for channel 0 */
#define GPIO_Motor_C0_PORT                                                 GPIOB
#define GPIO_Motor_C0_PIN                                          DL_GPIO_PIN_4
#define GPIO_Motor_C0_IOMUX                                      (IOMUX_PINCM17)
#define GPIO_Motor_C0_IOMUX_FUNC                     IOMUX_PINCM17_PF_TIMA1_CCP0
#define GPIO_Motor_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_Motor_C1_PORT                                                 GPIOB
#define GPIO_Motor_C1_PIN                                          DL_GPIO_PIN_1
#define GPIO_Motor_C1_IOMUX                                      (IOMUX_PINCM13)
#define GPIO_Motor_C1_IOMUX_FUNC                     IOMUX_PINCM13_PF_TIMA1_CCP1
#define GPIO_Motor_C1_IDX                                    DL_TIMER_CC_1_INDEX

/* Defines for Beep */
#define Beep_INST                                                          TIMG6
#define Beep_INST_IRQHandler                                    TIMG6_IRQHandler
#define Beep_INST_INT_IRQN                                      (TIMG6_INT_IRQn)
#define Beep_INST_CLK_FREQ                                              10000000
/* GPIO defines for channel 1 */
#define GPIO_Beep_C1_PORT                                                  GPIOA
#define GPIO_Beep_C1_PIN                                          DL_GPIO_PIN_22
#define GPIO_Beep_C1_IOMUX                                       (IOMUX_PINCM47)
#define GPIO_Beep_C1_IOMUX_FUNC                      IOMUX_PINCM47_PF_TIMG6_CCP1
#define GPIO_Beep_C1_IDX                                     DL_TIMER_CC_1_INDEX

/* Defines for Servo */
#define Servo_INST                                                         TIMG8
#define Servo_INST_IRQHandler                                   TIMG8_IRQHandler
#define Servo_INST_INT_IRQN                                     (TIMG8_INT_IRQn)
#define Servo_INST_CLK_FREQ                                               500000
/* GPIO defines for channel 0 */
#define GPIO_Servo_C0_PORT                                                 GPIOA
#define GPIO_Servo_C0_PIN                                         DL_GPIO_PIN_23
#define GPIO_Servo_C0_IOMUX                                      (IOMUX_PINCM53)
#define GPIO_Servo_C0_IOMUX_FUNC                     IOMUX_PINCM53_PF_TIMG8_CCP0
#define GPIO_Servo_C0_IDX                                    DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_Servo_C1_PORT                                                 GPIOA
#define GPIO_Servo_C1_PIN                                          DL_GPIO_PIN_2
#define GPIO_Servo_C1_IOMUX                                       (IOMUX_PINCM7)
#define GPIO_Servo_C1_IOMUX_FUNC                      IOMUX_PINCM7_PF_TIMG8_CCP1
#define GPIO_Servo_C1_IDX                                    DL_TIMER_CC_1_INDEX



/* Defines for Encoder_Count */
#define Encoder_Count_INST                                               (TIMG0)
#define Encoder_Count_INST_IRQHandler                           TIMG0_IRQHandler
#define Encoder_Count_INST_INT_IRQN                             (TIMG0_INT_IRQn)
#define Encoder_Count_INST_LOAD_VALUE                                   (49999U)




/* Defines for I2C_0 */
#define I2C_0_INST                                                          I2C0
#define I2C_0_INST_IRQHandler                                    I2C0_IRQHandler
#define I2C_0_INST_INT_IRQN                                        I2C0_INT_IRQn
#define I2C_0_BUS_SPEED_HZ                                                100000
#define GPIO_I2C_0_SDA_PORT                                                GPIOA
#define GPIO_I2C_0_SDA_PIN                                        DL_GPIO_PIN_28
#define GPIO_I2C_0_IOMUX_SDA                                      (IOMUX_PINCM3)
#define GPIO_I2C_0_IOMUX_SDA_FUNC                       IOMUX_PINCM3_PF_I2C0_SDA
#define GPIO_I2C_0_SCL_PORT                                                GPIOA
#define GPIO_I2C_0_SCL_PIN                                        DL_GPIO_PIN_31
#define GPIO_I2C_0_IOMUX_SCL                                      (IOMUX_PINCM6)
#define GPIO_I2C_0_IOMUX_SCL_FUNC                       IOMUX_PINCM6_PF_I2C0_SCL

/* Defines for I2C_1 */
#define I2C_1_INST                                                          I2C1
#define I2C_1_INST_IRQHandler                                    I2C1_IRQHandler
#define I2C_1_INST_INT_IRQN                                        I2C1_INT_IRQn
#define I2C_1_BUS_SPEED_HZ                                                100000
#define GPIO_I2C_1_SDA_PORT                                                GPIOB
#define GPIO_I2C_1_SDA_PIN                                         DL_GPIO_PIN_3
#define GPIO_I2C_1_IOMUX_SDA                                     (IOMUX_PINCM16)
#define GPIO_I2C_1_IOMUX_SDA_FUNC                      IOMUX_PINCM16_PF_I2C1_SDA
#define GPIO_I2C_1_SCL_PORT                                                GPIOB
#define GPIO_I2C_1_SCL_PIN                                         DL_GPIO_PIN_2
#define GPIO_I2C_1_IOMUX_SCL                                     (IOMUX_PINCM15)
#define GPIO_I2C_1_IOMUX_SCL_FUNC                      IOMUX_PINCM15_PF_I2C1_SCL


/* Defines for PRINTF */
#define PRINTF_INST                                                        UART0
#define PRINTF_INST_FREQUENCY                                            4000000
#define PRINTF_INST_IRQHandler                                  UART0_IRQHandler
#define PRINTF_INST_INT_IRQN                                      UART0_INT_IRQn
#define GPIO_PRINTF_RX_PORT                                                GPIOA
#define GPIO_PRINTF_TX_PORT                                                GPIOA
#define GPIO_PRINTF_RX_PIN                                        DL_GPIO_PIN_11
#define GPIO_PRINTF_TX_PIN                                        DL_GPIO_PIN_10
#define GPIO_PRINTF_IOMUX_RX                                     (IOMUX_PINCM22)
#define GPIO_PRINTF_IOMUX_TX                                     (IOMUX_PINCM21)
#define GPIO_PRINTF_IOMUX_RX_FUNC                      IOMUX_PINCM22_PF_UART0_RX
#define GPIO_PRINTF_IOMUX_TX_FUNC                      IOMUX_PINCM21_PF_UART0_TX
#define PRINTF_BAUD_RATE                                                (115200)
#define PRINTF_IBRD_4_MHZ_115200_BAUD                                        (2)
#define PRINTF_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for ZDT_MOTOR */
#define ZDT_MOTOR_INST                                                     UART2
#define ZDT_MOTOR_INST_FREQUENCY                                         4000000
#define ZDT_MOTOR_INST_IRQHandler                               UART2_IRQHandler
#define ZDT_MOTOR_INST_INT_IRQN                                   UART2_INT_IRQn
#define GPIO_ZDT_MOTOR_RX_PORT                                             GPIOB
#define GPIO_ZDT_MOTOR_TX_PORT                                             GPIOB
#define GPIO_ZDT_MOTOR_RX_PIN                                     DL_GPIO_PIN_16
#define GPIO_ZDT_MOTOR_TX_PIN                                     DL_GPIO_PIN_15
#define GPIO_ZDT_MOTOR_IOMUX_RX                                  (IOMUX_PINCM33)
#define GPIO_ZDT_MOTOR_IOMUX_TX                                  (IOMUX_PINCM32)
#define GPIO_ZDT_MOTOR_IOMUX_RX_FUNC                   IOMUX_PINCM33_PF_UART2_RX
#define GPIO_ZDT_MOTOR_IOMUX_TX_FUNC                   IOMUX_PINCM32_PF_UART2_TX
#define ZDT_MOTOR_BAUD_RATE                                             (115200)
#define ZDT_MOTOR_IBRD_4_MHZ_115200_BAUD                                     (2)
#define ZDT_MOTOR_FBRD_4_MHZ_115200_BAUD                                    (11)
/* Defines for HOST */
#define HOST_INST                                                          UART3
#define HOST_INST_FREQUENCY                                              4000000
#define HOST_INST_IRQHandler                                    UART3_IRQHandler
#define HOST_INST_INT_IRQN                                        UART3_INT_IRQn
#define GPIO_HOST_RX_PORT                                                  GPIOB
#define GPIO_HOST_TX_PORT                                                  GPIOB
#define GPIO_HOST_RX_PIN                                          DL_GPIO_PIN_13
#define GPIO_HOST_TX_PIN                                          DL_GPIO_PIN_12
#define GPIO_HOST_IOMUX_RX                                       (IOMUX_PINCM30)
#define GPIO_HOST_IOMUX_TX                                       (IOMUX_PINCM29)
#define GPIO_HOST_IOMUX_RX_FUNC                        IOMUX_PINCM30_PF_UART3_RX
#define GPIO_HOST_IOMUX_TX_FUNC                        IOMUX_PINCM29_PF_UART3_TX
#define HOST_BAUD_RATE                                                  (115200)
#define HOST_IBRD_4_MHZ_115200_BAUD                                          (2)
#define HOST_FBRD_4_MHZ_115200_BAUD                                         (11)
/* Defines for Bluetooth */
#define Bluetooth_INST                                                     UART1
#define Bluetooth_INST_FREQUENCY                                         4000000
#define Bluetooth_INST_IRQHandler                               UART1_IRQHandler
#define Bluetooth_INST_INT_IRQN                                   UART1_INT_IRQn
#define GPIO_Bluetooth_RX_PORT                                             GPIOB
#define GPIO_Bluetooth_TX_PORT                                             GPIOB
#define GPIO_Bluetooth_RX_PIN                                      DL_GPIO_PIN_7
#define GPIO_Bluetooth_TX_PIN                                      DL_GPIO_PIN_6
#define GPIO_Bluetooth_IOMUX_RX                                  (IOMUX_PINCM24)
#define GPIO_Bluetooth_IOMUX_TX                                  (IOMUX_PINCM23)
#define GPIO_Bluetooth_IOMUX_RX_FUNC                   IOMUX_PINCM24_PF_UART1_RX
#define GPIO_Bluetooth_IOMUX_TX_FUNC                   IOMUX_PINCM23_PF_UART1_TX
#define Bluetooth_BAUD_RATE                                               (9600)
#define Bluetooth_IBRD_4_MHZ_9600_BAUD                                      (26)
#define Bluetooth_FBRD_4_MHZ_9600_BAUD                                       (3)





/* Port definition for Pin Group Lights */
#define Lights_PORT                                                      (GPIOA)

/* Defines for Light: GPIOA.18 with pinCMx 40 on package pin 11 */
#define Lights_Light_PIN                                        (DL_GPIO_PIN_18)
#define Lights_Light_IOMUX                                       (IOMUX_PINCM40)
/* Port definition for Pin Group LED */
#define LED_PORT                                                         (GPIOB)

/* Defines for Board: GPIOB.22 with pinCMx 50 on package pin 21 */
#define LED_Board_PIN                                           (DL_GPIO_PIN_22)
#define LED_Board_IOMUX                                          (IOMUX_PINCM50)
/* Defines for Led1: GPIOB.11 with pinCMx 28 on package pin 63 */
#define LED_Led1_PIN                                            (DL_GPIO_PIN_11)
#define LED_Led1_IOMUX                                           (IOMUX_PINCM28)
/* Defines for Led2: GPIOB.21 with pinCMx 49 on package pin 20 */
#define LED_Led2_PIN                                            (DL_GPIO_PIN_21)
#define LED_Led2_IOMUX                                           (IOMUX_PINCM49)
/* Defines for Buzzer: GPIOB.17 with pinCMx 43 on package pin 14 */
#define LED_Buzzer_PIN                                          (DL_GPIO_PIN_17)
#define LED_Buzzer_IOMUX                                         (IOMUX_PINCM43)
/* Defines for LeftA: GPIOA.15 with pinCMx 37 on package pin 8 */
#define Encoder_LeftA_PORT                                               (GPIOA)
// groups represented: ["Key","Encoder"]
// pins affected: ["Key1","Key2","Key4","LeftA","RightA"]
#define GPIO_MULTIPLE_GPIOA_INT_IRQN                            (GPIOA_INT_IRQn)
#define GPIO_MULTIPLE_GPIOA_INT_IIDX            (DL_INTERRUPT_GROUP1_IIDX_GPIOA)
#define Encoder_LeftA_IIDX                                  (DL_GPIO_IIDX_DIO15)
#define Encoder_LeftA_PIN                                       (DL_GPIO_PIN_15)
#define Encoder_LeftA_IOMUX                                      (IOMUX_PINCM37)
/* Defines for LeftB: GPIOA.16 with pinCMx 38 on package pin 9 */
#define Encoder_LeftB_PORT                                               (GPIOA)
#define Encoder_LeftB_PIN                                       (DL_GPIO_PIN_16)
#define Encoder_LeftB_IOMUX                                      (IOMUX_PINCM38)
/* Defines for RightA: GPIOA.17 with pinCMx 39 on package pin 10 */
#define Encoder_RightA_PORT                                              (GPIOA)
#define Encoder_RightA_IIDX                                 (DL_GPIO_IIDX_DIO17)
#define Encoder_RightA_PIN                                      (DL_GPIO_PIN_17)
#define Encoder_RightA_IOMUX                                     (IOMUX_PINCM39)
/* Defines for RightB: GPIOB.9 with pinCMx 26 on package pin 61 */
#define Encoder_RightB_PORT                                              (GPIOB)
#define Encoder_RightB_PIN                                       (DL_GPIO_PIN_9)
#define Encoder_RightB_IOMUX                                     (IOMUX_PINCM26)
/* Defines for Key1: GPIOA.25 with pinCMx 55 on package pin 26 */
#define Key_Key1_PORT                                                    (GPIOA)
#define Key_Key1_IIDX                                       (DL_GPIO_IIDX_DIO25)
#define Key_Key1_PIN                                            (DL_GPIO_PIN_25)
#define Key_Key1_IOMUX                                           (IOMUX_PINCM55)
/* Defines for Key2: GPIOA.26 with pinCMx 59 on package pin 30 */
#define Key_Key2_PORT                                                    (GPIOA)
#define Key_Key2_IIDX                                       (DL_GPIO_IIDX_DIO26)
#define Key_Key2_PIN                                            (DL_GPIO_PIN_26)
#define Key_Key2_IOMUX                                           (IOMUX_PINCM59)
/* Defines for Key3: GPIOB.23 with pinCMx 51 on package pin 22 */
#define Key_Key3_PORT                                                    (GPIOB)
// pins affected by this interrupt request:["Key3"]
#define Key_GPIOB_INT_IRQN                                      (GPIOB_INT_IRQn)
#define Key_GPIOB_INT_IIDX                      (DL_INTERRUPT_GROUP1_IIDX_GPIOB)
#define Key_Key3_IIDX                                       (DL_GPIO_IIDX_DIO23)
#define Key_Key3_PIN                                            (DL_GPIO_PIN_23)
#define Key_Key3_IOMUX                                           (IOMUX_PINCM51)
/* Defines for Key4: GPIOA.29 with pinCMx 4 on package pin 36 */
#define Key_Key4_PORT                                                    (GPIOA)
#define Key_Key4_IIDX                                       (DL_GPIO_IIDX_DIO29)
#define Key_Key4_PIN                                            (DL_GPIO_PIN_29)
#define Key_Key4_IOMUX                                            (IOMUX_PINCM4)
/* Defines for AIN1: GPIOA.13 with pinCMx 35 on package pin 6 */
#define MotorDirection_AIN1_PORT                                         (GPIOA)
#define MotorDirection_AIN1_PIN                                 (DL_GPIO_PIN_13)
#define MotorDirection_AIN1_IOMUX                                (IOMUX_PINCM35)
/* Defines for AIN2: GPIOA.12 with pinCMx 34 on package pin 5 */
#define MotorDirection_AIN2_PORT                                         (GPIOA)
#define MotorDirection_AIN2_PIN                                 (DL_GPIO_PIN_12)
#define MotorDirection_AIN2_IOMUX                                (IOMUX_PINCM34)
/* Defines for BIN1: GPIOB.0 with pinCMx 12 on package pin 47 */
#define MotorDirection_BIN1_PORT                                         (GPIOB)
#define MotorDirection_BIN1_PIN                                  (DL_GPIO_PIN_0)
#define MotorDirection_BIN1_IOMUX                                (IOMUX_PINCM12)
/* Defines for BIN2: GPIOB.8 with pinCMx 25 on package pin 60 */
#define MotorDirection_BIN2_PORT                                         (GPIOB)
#define MotorDirection_BIN2_PIN                                  (DL_GPIO_PIN_8)
#define MotorDirection_BIN2_IOMUX                                (IOMUX_PINCM25)
/* Defines for Track1: GPIOA.24 with pinCMx 54 on package pin 25 */
#define Tracker_Track1_PORT                                              (GPIOA)
#define Tracker_Track1_PIN                                      (DL_GPIO_PIN_24)
#define Tracker_Track1_IOMUX                                     (IOMUX_PINCM54)
/* Defines for Track2: GPIOB.25 with pinCMx 56 on package pin 27 */
#define Tracker_Track2_PORT                                              (GPIOB)
#define Tracker_Track2_PIN                                      (DL_GPIO_PIN_25)
#define Tracker_Track2_IOMUX                                     (IOMUX_PINCM56)
/* Defines for Track3: GPIOB.24 with pinCMx 52 on package pin 23 */
#define Tracker_Track3_PORT                                              (GPIOB)
#define Tracker_Track3_PIN                                      (DL_GPIO_PIN_24)
#define Tracker_Track3_IOMUX                                     (IOMUX_PINCM52)
/* Defines for Track4: GPIOB.20 with pinCMx 48 on package pin 19 */
#define Tracker_Track4_PORT                                              (GPIOB)
#define Tracker_Track4_PIN                                      (DL_GPIO_PIN_20)
#define Tracker_Track4_IOMUX                                     (IOMUX_PINCM48)
/* Defines for Track5: GPIOA.14 with pinCMx 36 on package pin 7 */
#define Tracker_Track5_PORT                                              (GPIOA)
#define Tracker_Track5_PIN                                      (DL_GPIO_PIN_14)
#define Tracker_Track5_IOMUX                                     (IOMUX_PINCM36)
/* Defines for Track6: GPIOB.18 with pinCMx 44 on package pin 15 */
#define Tracker_Track6_PORT                                              (GPIOB)
#define Tracker_Track6_PIN                                      (DL_GPIO_PIN_18)
#define Tracker_Track6_IOMUX                                     (IOMUX_PINCM44)
/* Defines for Track7: GPIOB.19 with pinCMx 45 on package pin 16 */
#define Tracker_Track7_PORT                                              (GPIOB)
#define Tracker_Track7_PIN                                      (DL_GPIO_PIN_19)
#define Tracker_Track7_IOMUX                                     (IOMUX_PINCM45)
/* Defines for Track8: GPIOA.30 with pinCMx 5 on package pin 37 */
#define Tracker_Track8_PORT                                              (GPIOA)
#define Tracker_Track8_PIN                                      (DL_GPIO_PIN_30)
#define Tracker_Track8_IOMUX                                      (IOMUX_PINCM5)
/* Port definition for Pin Group Ultrasonic */
#define Ultrasonic_PORT                                                  (GPIOB)

/* Defines for Trig: GPIOB.10 with pinCMx 27 on package pin 62 */
#define Ultrasonic_Trig_PIN                                     (DL_GPIO_PIN_10)
#define Ultrasonic_Trig_IOMUX                                    (IOMUX_PINCM27)
/* Defines for Echo: GPIOB.14 with pinCMx 31 on package pin 2 */
#define Ultrasonic_Echo_PIN                                     (DL_GPIO_PIN_14)
#define Ultrasonic_Echo_IOMUX                                    (IOMUX_PINCM31)


/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);
void SYSCFG_DL_Motor_init(void);
void SYSCFG_DL_Beep_init(void);
void SYSCFG_DL_Servo_init(void);
void SYSCFG_DL_Encoder_Count_init(void);
void SYSCFG_DL_I2C_0_init(void);
void SYSCFG_DL_I2C_1_init(void);
void SYSCFG_DL_PRINTF_init(void);
void SYSCFG_DL_ZDT_MOTOR_init(void);
void SYSCFG_DL_HOST_init(void);
void SYSCFG_DL_Bluetooth_init(void);


bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
