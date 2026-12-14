/**
  ******************************************************************************
  * @file    system_stm32f4xx.c
  * @author  MCD Application Team
  * @brief   CMSIS Cortex-M4 Device Peripheral Access Layer System Source File.
  *
  *   This file provides two functions and one global variable to be called from
  *   user application:
  *      - SystemInit(): This function is called at startup just after reset and
  *                      before branch to main program. This call is made inside
  *                      the "startup_stm32f4xx.s" file.
  *
  *      - SystemCoreClock variable: Contains the core clock (HCLK), it can be used
  *                                  by the user application to setup the SysTick
  *                                  timer or configure other parameters.
  *
  *      - SystemCoreClockUpdate(): Updates the variable SystemCoreClock and must
  *                                 be called whenever the core clock is changed
  *                                 during program execution.
  *
  *
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/** @addtogroup CMSIS
  * @{
  */

/** @addtogroup stm32f4xx_system
  * @{
  */

/** @addtogroup STM32F4xx_System_Private_Includes
  * @{
  */


#include "stm32f4xx.h"  /* Подключает определения регистров STM32 и функции CMSIS */

#if !defined  (HSE_VALUE)  /* Компилирует ветку при выполнении условия !defined (HSE_VALUE) */
  #define HSE_VALUE    ((uint32_t)25000000) /*!< Default value of the External oscillator in Hz */
#endif /* HSE_VALUE */

#if !defined  (HSI_VALUE)  /* Компилирует ветку при выполнении условия !defined (HSI_VALUE) */
  #define HSI_VALUE    ((uint32_t)16000000) /*!< Value of the Internal oscillator in Hz*/
#endif /* HSI_VALUE */

/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_TypesDefinitions
  * @{
  */

/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_Defines
  * @{
  */

/************************* Miscellaneous Configuration ************************/
/*!< Uncomment the following line if you need to use external SRAM or SDRAM as data memory  */
#if defined(STM32F405xx) || defined(STM32F415xx) || defined(STM32F407xx) || defined(STM32F417xx)\
 || defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F469xx) || defined(STM32F479xx) || defined(STM32F412Zx) || defined(STM32F412Vx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
/* #define DATA_IN_ExtSRAM */
#endif /* STM32F40xxx || STM32F41xxx || STM32F42xxx || STM32F43xxx || STM32F469xx || STM32F479xx ||\
          STM32F412Zx || STM32F412Vx */

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F446xx) || defined(STM32F469xx) || defined(STM32F479xx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
/* #define DATA_IN_ExtSDRAM */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx || STM32F446xx || STM32F469xx ||\
          STM32F479xx */

/* Note: Following vector table addresses must be defined in line with linker
         configuration. */
/*!< Uncomment the following line if you need to relocate the vector table
     anywhere in Flash or SRAM, else it will be located at the base address
     of the Flash. */
/* #define USER_VECT_TAB_ADDRESS */

#if defined(USER_VECT_TAB_ADDRESS)  /* Компилирует ветку при выполнении условия defined(USER_VECT_TAB_ADDRESS) */
/*!< Uncomment the following line if you need to relocate your vector Table
     in SRAM else user remap will be done in Flash. */
/* #define VECT_TAB_SRAM */
#if defined(VECT_TAB_SRAM)  /* Компилирует ветку при выполнении условия defined(VECT_TAB_SRAM) */
#define VECT_TAB_BASE_ADDRESS   SRAM_BASE       /*!< Vector Table base address field.
                                                     This value must be a multiple of 0x200. */
#else  /* Выбирает альтернативную конфигурацию */
#define VECT_TAB_BASE_ADDRESS   FLASH_BASE      /*!< Vector Table base address field.
                                                     This value must be a multiple of 0x200. */
#endif /* VECT_TAB_SRAM */
#if !defined(VECT_TAB_OFFSET)  /* Компилирует ветку при выполнении условия !defined(VECT_TAB_OFFSET) */
#define VECT_TAB_OFFSET         0x00000000U     /*!< Vector Table offset field.
                                                     This value must be a multiple of 0x200. */
#endif /* VECT_TAB_OFFSET */
#endif /* USER_VECT_TAB_ADDRESS */
/******************************************************************************/

/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_Macros
  * @{
  */

/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_Variables
  * @{
  */
  /* This variable is updated in three ways:
      1) by calling CMSIS function SystemCoreClockUpdate()
      2) by calling HAL API function HAL_RCC_GetHCLKFreq()
      3) each time HAL_RCC_ClockConfig() is called to configure the system clock frequency
         Note: If you use this function to configure the system clock; then there
               is no need to call the 2 first functions listed above, since SystemCoreClock
               variable is updated automatically.
  */
uint32_t SystemCoreClock = 16000000;  /* Инициализирует SystemCoreClock указанным значением */
const uint8_t AHBPrescTable[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9};  /* Инициализирует AHBPrescTable[16] указанным значением */
const uint8_t APBPrescTable[8]  = {0, 0, 0, 0, 1, 2, 3, 4};  /* Инициализирует APBPrescTable[8] указанным значением */
/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_FunctionPrototypes
  * @{
  */

#if defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM)  /* Компилирует ветку при выполнении условия defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM) */
  static void SystemInit_ExtMemCtl(void);  /* Объявляет функцию — Настраивает внешнюю память при включении соответствующей опции */
#endif /* DATA_IN_ExtSRAM || DATA_IN_ExtSDRAM */

/**
  * @}
  */

/** @addtogroup STM32F4xx_System_Private_Functions
  * @{
  */

/**
  * @brief  Setup the microcontroller system
  *         Initialize the FPU setting, vector table location and External memory
  *         configuration.
  * @param  None
  * @retval None
  */
void SystemInit(void)  /* Настраивает системные параметры ядра при запуске */
{  /* Открывает тело блока */
  /* FPU settings ------------------------------------------------------------*/
  #if (__FPU_PRESENT == 1) && (__FPU_USED == 1)  /* Компилирует ветку при выполнении условия (__FPU_PRESENT == 1) && (__FPU_USED == 1) */
    SCB->CPACR |= ((3UL << 10*2)|(3UL << 11*2));  /* set CP10 and CP11 Full Access */
  #endif  /* Завершает условную компиляцию */

#if defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM)  /* Компилирует ветку при выполнении условия defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM) */
  SystemInit_ExtMemCtl();  /* Настраивает внешнюю память при включении соответствующей опции */
#endif /* DATA_IN_ExtSRAM || DATA_IN_ExtSDRAM */

  /* Configure the Vector Table location -------------------------------------*/
#if defined(USER_VECT_TAB_ADDRESS)  /* Компилирует ветку при выполнении условия defined(USER_VECT_TAB_ADDRESS) */
  SCB->VTOR = VECT_TAB_BASE_ADDRESS | VECT_TAB_OFFSET; /* Vector Table Relocation in Internal Flash or SRAM */
#else  /* Выбирает альтернативную конфигурацию */
  SCB->VTOR = FLASH_BASE; /* Default Vector Table Location at the base address of Internal Flash */
#endif /* USER_VECT_TAB_ADDRESS */
}  /* Закрывает функции SystemInit */

/**
   * @brief  Update SystemCoreClock variable according to Clock Register Values.
  *         The SystemCoreClock variable contains the core clock (HCLK), it can
  *         be used by the user application to setup the SysTick timer or configure
  *         other parameters.
  *
  * @note   Each time the core clock (HCLK) changes, this function must be called
  *         to update SystemCoreClock variable value. Otherwise, any configuration
  *         based on this variable will be incorrect.
  *
  * @note   - The system frequency computed by this function is not the real
  *           frequency in the chip. It is calculated based on the predefined
  *           constant and the selected clock source:
  *
  *           - If SYSCLK source is HSI, SystemCoreClock will contain the HSI_VALUE(*)
  *
  *           - If SYSCLK source is HSE, SystemCoreClock will contain the HSE_VALUE(**)
  *
  *           - If SYSCLK source is PLL, SystemCoreClock will contain the HSE_VALUE(**)
  *             or HSI_VALUE(*) multiplied/divided by the PLL factors.
  *
  *         (*) HSI_VALUE is a constant defined in stm32f4xx_hal_conf.h file (default value
  *             16 MHz) but the real value may vary depending on the variations
  *             in voltage and temperature.
  *
  *         (**) HSE_VALUE is a constant defined in stm32f4xx_hal_conf.h file (its value
  *              depends on the application requirements), user has to ensure that HSE_VALUE
  *              is same as the real frequency of the crystal used. Otherwise, this function
  *              may have wrong result.
  *
  *         - The result of this function could be not correct when using fractional
  *           value for HSE crystal.
  *
  * @param  None
  * @retval None
  */
void SystemCoreClockUpdate(void)  /* Пересчитывает частоту ядра по конфигурации RCC */
{  /* Открывает тело блока */
  uint32_t tmp, pllvco, pllp, pllsource, pllm;  /* Объявляет pllm для использования в этом модуле */

  /* Get SYSCLK source -------------------------------------------------------*/
  tmp = RCC->CFGR & RCC_CFGR_SWS;  /* Вычисляет tmp по выражению справа */

  switch (tmp)  /* Выбирает ветку по значению выражения: (tmp) */
  {  /* Открывает тело функции SystemCoreClockUpdate */
    case 0x00:  /* HSI used as system clock source */
      SystemCoreClock = HSI_VALUE;  /* Вычисляет SystemCoreClock по выражению справа */
      break;  /* Выходит из текущего цикла или ветки switch */
    case 0x04:  /* HSE used as system clock source */
      SystemCoreClock = HSE_VALUE;  /* Вычисляет SystemCoreClock по выражению справа */
      break;  /* Выходит из текущего цикла или ветки switch */
    case 0x08:  /* PLL used as system clock source */

      /* PLL_VCO = (HSE_VALUE or HSI_VALUE / PLL_M) * PLL_N
         SYSCLK = PLL_VCO / PLL_P
         */
      pllsource = (RCC->PLLCFGR & RCC_PLLCFGR_PLLSRC) >> 22;  /* Вычисляет pllsource по выражению справа */
      pllm = RCC->PLLCFGR & RCC_PLLCFGR_PLLM;  /* Вычисляет pllm по выражению справа */

      if (pllsource != 0)  /* Выполняет блок, если истинно условие: (pllsource != 0) */
      {  /* Открывает тело функции switch */
        /* HSE used as PLL clock source */
        pllvco = (HSE_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);  /* Вычисляет pllvco по выражению справа */
      }  /* Закрывает функции if */
      else  /* Выполняется при ложности предыдущего условия */
      {  /* Открывает тело функции switch */
        /* HSI used as PLL clock source */
        pllvco = (HSI_VALUE / pllm) * ((RCC->PLLCFGR & RCC_PLLCFGR_PLLN) >> 6);  /* Вычисляет pllvco по выражению справа */
      }  /* Закрывает блока */

      pllp = (((RCC->PLLCFGR & RCC_PLLCFGR_PLLP) >>16) + 1 ) *2;  /* Вычисляет pllp по выражению справа */
      SystemCoreClock = pllvco/pllp;  /* Вычисляет SystemCoreClock по выражению справа */
      break;  /* Выходит из текущего цикла или ветки switch */
    default:  /* Обрабатывает значение, для которого нет отдельной ветки */
      SystemCoreClock = HSI_VALUE;  /* Вычисляет SystemCoreClock по выражению справа */
      break;  /* Выходит из текущего цикла или ветки switch */
  }  /* Закрывает функции switch */
  /* Compute HCLK frequency --------------------------------------------------*/
  /* Get HCLK prescaler */
  tmp = AHBPrescTable[((RCC->CFGR & RCC_CFGR_HPRE) >> 4)];  /* Вычисляет tmp по выражению справа */
  /* HCLK frequency */
  SystemCoreClock >>= tmp;  /* Объявляет tmp для использования в этом модуле */
}  /* Закрывает функции SystemCoreClockUpdate */

#if defined (DATA_IN_ExtSRAM) && defined (DATA_IN_ExtSDRAM)  /* Компилирует ветку при выполнении условия defined (DATA_IN_ExtSRAM) && defined (DATA_IN_ExtSDRAM) */
#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F469xx) || defined(STM32F479xx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
/**
  * @brief  Setup the external memory controller.
  *         Called in startup_stm32f4xx.s before jump to main.
  *         This function configures the external memories (SRAM/SDRAM)
  *         This SRAM/SDRAM will be used as program data memory (including heap and stack).
  * @param  None
  * @retval None
  */
void SystemInit_ExtMemCtl(void)  /* Настраивает внешнюю память при включении соответствующей опции */
{  /* Открывает тело блока */
  __IO uint32_t tmp = 0x00;  /* Инициализирует tmp указанным значением */

  register uint32_t tmpreg = 0, timeout = 0xFFFF;  /* Инициализирует tmpreg указанным значением */
  register __IO uint32_t index;  /* Объявляет index для использования в этом модуле */

  /* Enable GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH and GPIOI interface clock */
  RCC->AHB1ENR |= 0x000001F8;  /* Обновляет регистр RCC->AHB1ENR указанным значением или маской */

  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  /* Вычисляет tmp по выражению справа */

  /* Connect PDx pins to FMC Alternate function */
  GPIOD->AFR[0]  = 0x00CCC0CC;  /* Обновляет регистр GPIOD->AFR[0] указанным значением или маской */
  GPIOD->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOD->AFR[1] указанным значением или маской */
  /* Configure PDx pins in Alternate function mode */
  GPIOD->MODER   = 0xAAAA0A8A;  /* Обновляет регистр GPIOD->MODER указанным значением или маской */
  /* Configure PDx pins speed to 100 MHz */
  GPIOD->OSPEEDR = 0xFFFF0FCF;  /* Обновляет регистр GPIOD->OSPEEDR указанным значением или маской */
  /* Configure PDx pins Output type to push-pull */
  GPIOD->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOD->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PDx pins */
  GPIOD->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOD->PUPDR указанным значением или маской */

  /* Connect PEx pins to FMC Alternate function */
  GPIOE->AFR[0]  = 0xC00CC0CC;  /* Обновляет регистр GPIOE->AFR[0] указанным значением или маской */
  GPIOE->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOE->AFR[1] указанным значением или маской */
  /* Configure PEx pins in Alternate function mode */
  GPIOE->MODER   = 0xAAAA828A;  /* Обновляет регистр GPIOE->MODER указанным значением или маской */
  /* Configure PEx pins speed to 100 MHz */
  GPIOE->OSPEEDR = 0xFFFFC3CF;  /* Обновляет регистр GPIOE->OSPEEDR указанным значением или маской */
  /* Configure PEx pins Output type to push-pull */
  GPIOE->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOE->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PEx pins */
  GPIOE->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOE->PUPDR указанным значением или маской */

  /* Connect PFx pins to FMC Alternate function */
  GPIOF->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOF->AFR[0] указанным значением или маской */
  GPIOF->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOF->AFR[1] указанным значением или маской */
  /* Configure PFx pins in Alternate function mode */
  GPIOF->MODER   = 0xAA800AAA;  /* Обновляет регистр GPIOF->MODER указанным значением или маской */
  /* Configure PFx pins speed to 50 MHz */
  GPIOF->OSPEEDR = 0xAA800AAA;  /* Обновляет регистр GPIOF->OSPEEDR указанным значением или маской */
  /* Configure PFx pins Output type to push-pull */
  GPIOF->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOF->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PFx pins */
  GPIOF->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOF->PUPDR указанным значением или маской */

  /* Connect PGx pins to FMC Alternate function */
  GPIOG->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOG->AFR[0] указанным значением или маской */
  GPIOG->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOG->AFR[1] указанным значением или маской */
  /* Configure PGx pins in Alternate function mode */
  GPIOG->MODER   = 0xAAAAAAAA;  /* Обновляет регистр GPIOG->MODER указанным значением или маской */
  /* Configure PGx pins speed to 50 MHz */
  GPIOG->OSPEEDR = 0xAAAAAAAA;  /* Обновляет регистр GPIOG->OSPEEDR указанным значением или маской */
  /* Configure PGx pins Output type to push-pull */
  GPIOG->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOG->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PGx pins */
  GPIOG->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOG->PUPDR указанным значением или маской */

  /* Connect PHx pins to FMC Alternate function */
  GPIOH->AFR[0]  = 0x00C0CC00;  /* Обновляет регистр GPIOH->AFR[0] указанным значением или маской */
  GPIOH->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOH->AFR[1] указанным значением или маской */
  /* Configure PHx pins in Alternate function mode */
  GPIOH->MODER   = 0xAAAA08A0;  /* Обновляет регистр GPIOH->MODER указанным значением или маской */
  /* Configure PHx pins speed to 50 MHz */
  GPIOH->OSPEEDR = 0xAAAA08A0;  /* Обновляет регистр GPIOH->OSPEEDR указанным значением или маской */
  /* Configure PHx pins Output type to push-pull */
  GPIOH->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOH->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PHx pins */
  GPIOH->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOH->PUPDR указанным значением или маской */

  /* Connect PIx pins to FMC Alternate function */
  GPIOI->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOI->AFR[0] указанным значением или маской */
  GPIOI->AFR[1]  = 0x00000CC0;  /* Обновляет регистр GPIOI->AFR[1] указанным значением или маской */
  /* Configure PIx pins in Alternate function mode */
  GPIOI->MODER   = 0x0028AAAA;  /* Обновляет регистр GPIOI->MODER указанным значением или маской */
  /* Configure PIx pins speed to 50 MHz */
  GPIOI->OSPEEDR = 0x0028AAAA;  /* Обновляет регистр GPIOI->OSPEEDR указанным значением или маской */
  /* Configure PIx pins Output type to push-pull */
  GPIOI->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOI->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PIx pins */
  GPIOI->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOI->PUPDR указанным значением или маской */

/*-- FMC Configuration -------------------------------------------------------*/
  /* Enable the FMC interface clock */
  RCC->AHB3ENR |= 0x00000001;  /* Обновляет регистр RCC->AHB3ENR указанным значением или маской */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB3ENR, RCC_AHB3ENR_FMCEN);  /* Вычисляет tmp по выражению справа */

  FMC_Bank5_6->SDCR[0] = 0x000019E4;  /* Обновляет регистр FMC_Bank5_6->SDCR[0] указанным значением или маской */
  FMC_Bank5_6->SDTR[0] = 0x01115351;  /* Обновляет регистр FMC_Bank5_6->SDTR[0] указанным значением или маской */

  /* SDRAM initialization sequence */
  /* Clock enable command */
  FMC_Bank5_6->SDCMR = 0x00000011;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Delay */
  for (index = 0; index<1000; index++);  /* Повторяет блок с заданным счётчиком и условием: (index = 0; index<1000; index++); */

  /* PALL command */
  FMC_Bank5_6->SDCMR = 0x00000012;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Auto refresh command */
  FMC_Bank5_6->SDCMR = 0x00000073;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* MRD register program */
  FMC_Bank5_6->SDCMR = 0x00046014;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Set refresh count */
  tmpreg = FMC_Bank5_6->SDRTR;  /* Вычисляет tmpreg по выражению справа */
  FMC_Bank5_6->SDRTR = (tmpreg | (0x0000027C<<1));  /* Обновляет регистр FMC_Bank5_6->SDRTR указанным значением или маской */

  /* Disable write protection */
  tmpreg = FMC_Bank5_6->SDCR[0];  /* Вычисляет tmpreg по выражению справа */
  FMC_Bank5_6->SDCR[0] = (tmpreg & 0xFFFFFDFF);  /* Обновляет регистр FMC_Bank5_6->SDCR[0] указанным значением или маской */

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)  /* Компилирует ветку при выполнении условия defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx) */
  /* Configure and enable Bank1_SRAM2 */
  FMC_Bank1->BTCR[2]  = 0x00001011;  /* Обновляет регистр FMC_Bank1->BTCR[2] указанным значением или маской */
  FMC_Bank1->BTCR[3]  = 0x00000201;  /* Обновляет регистр FMC_Bank1->BTCR[3] указанным значением или маской */
  FMC_Bank1E->BWTR[2] = 0x0fffffff;  /* Обновляет регистр FMC_Bank1E->BWTR[2] указанным значением или маской */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx */
#if defined(STM32F469xx) || defined(STM32F479xx)  /* Компилирует ветку при выполнении условия defined(STM32F469xx) || defined(STM32F479xx) */
  /* Configure and enable Bank1_SRAM2 */
  FMC_Bank1->BTCR[2]  = 0x00001091;  /* Обновляет регистр FMC_Bank1->BTCR[2] указанным значением или маской */
  FMC_Bank1->BTCR[3]  = 0x00110212;  /* Обновляет регистр FMC_Bank1->BTCR[3] указанным значением или маской */
  FMC_Bank1E->BWTR[2] = 0x0fffffff;  /* Обновляет регистр FMC_Bank1E->BWTR[2] указанным значением или маской */
#endif /* STM32F469xx || STM32F479xx */

  (void)(tmp);  /* Продолжает вычисление условия или выражения с предыдущей строки */
}  /* Закрывает функции SystemInit_ExtMemCtl */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx || STM32F469xx || STM32F479xx */
#elif defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM)  /* Компилирует ветку при выполнении условия defined (DATA_IN_ExtSRAM) || defined (DATA_IN_ExtSDRAM) */
/**
  * @brief  Setup the external memory controller.
  *         Called in startup_stm32f4xx.s before jump to main.
  *         This function configures the external memories (SRAM/SDRAM)
  *         This SRAM/SDRAM will be used as program data memory (including heap and stack).
  * @param  None
  * @retval None
  */
void SystemInit_ExtMemCtl(void)  /* Настраивает внешнюю память при включении соответствующей опции */
{  /* Открывает тело блока */
  __IO uint32_t tmp = 0x00;  /* Инициализирует tmp указанным значением */
#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F446xx) || defined(STM32F469xx) || defined(STM32F479xx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
#if defined (DATA_IN_ExtSDRAM)  /* Компилирует ветку при выполнении условия defined (DATA_IN_ExtSDRAM) */
  register uint32_t tmpreg = 0, timeout = 0xFFFF;  /* Инициализирует tmpreg указанным значением */
  register __IO uint32_t index;  /* Объявляет index для использования в этом модуле */

#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  /* Enable GPIOA, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG interface
      clock */
  RCC->AHB1ENR |= 0x0000007D;  /* Обновляет регистр RCC->AHB1ENR указанным значением или маской */
#else  /* Выбирает альтернативную конфигурацию */
  /* Enable GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH and GPIOI interface
      clock */
  RCC->AHB1ENR |= 0x000001F8;  /* Обновляет регистр RCC->AHB1ENR указанным значением или маской */
#endif /* STM32F446xx */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);  /* Вычисляет tmp по выражению справа */

#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  /* Connect PAx pins to FMC Alternate function */
  GPIOA->AFR[0]  |= 0xC0000000;  /* Обновляет регистр GPIOA->AFR[0] указанным значением или маской */
  GPIOA->AFR[1]  |= 0x00000000;  /* Обновляет регистр GPIOA->AFR[1] указанным значением или маской */
  /* Configure PDx pins in Alternate function mode */
  GPIOA->MODER   |= 0x00008000;  /* Обновляет регистр GPIOA->MODER указанным значением или маской */
  /* Configure PDx pins speed to 50 MHz */
  GPIOA->OSPEEDR |= 0x00008000;  /* Обновляет регистр GPIOA->OSPEEDR указанным значением или маской */
  /* Configure PDx pins Output type to push-pull */
  GPIOA->OTYPER  |= 0x00000000;  /* Обновляет регистр GPIOA->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PDx pins */
  GPIOA->PUPDR   |= 0x00000000;  /* Обновляет регистр GPIOA->PUPDR указанным значением или маской */

  /* Connect PCx pins to FMC Alternate function */
  GPIOC->AFR[0]  |= 0x00CC0000;  /* Обновляет регистр GPIOC->AFR[0] указанным значением или маской */
  GPIOC->AFR[1]  |= 0x00000000;  /* Обновляет регистр GPIOC->AFR[1] указанным значением или маской */
  /* Configure PDx pins in Alternate function mode */
  GPIOC->MODER   |= 0x00000A00;  /* Обновляет регистр GPIOC->MODER указанным значением или маской */
  /* Configure PDx pins speed to 50 MHz */
  GPIOC->OSPEEDR |= 0x00000A00;  /* Обновляет регистр GPIOC->OSPEEDR указанным значением или маской */
  /* Configure PDx pins Output type to push-pull */
  GPIOC->OTYPER  |= 0x00000000;  /* Обновляет регистр GPIOC->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PDx pins */
  GPIOC->PUPDR   |= 0x00000000;  /* Обновляет регистр GPIOC->PUPDR указанным значением или маской */
#endif /* STM32F446xx */

  /* Connect PDx pins to FMC Alternate function */
  GPIOD->AFR[0]  = 0x000000CC;  /* Обновляет регистр GPIOD->AFR[0] указанным значением или маской */
  GPIOD->AFR[1]  = 0xCC000CCC;  /* Обновляет регистр GPIOD->AFR[1] указанным значением или маской */
  /* Configure PDx pins in Alternate function mode */
  GPIOD->MODER   = 0xA02A000A;  /* Обновляет регистр GPIOD->MODER указанным значением или маской */
  /* Configure PDx pins speed to 50 MHz */
  GPIOD->OSPEEDR = 0xA02A000A;  /* Обновляет регистр GPIOD->OSPEEDR указанным значением или маской */
  /* Configure PDx pins Output type to push-pull */
  GPIOD->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOD->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PDx pins */
  GPIOD->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOD->PUPDR указанным значением или маской */

  /* Connect PEx pins to FMC Alternate function */
  GPIOE->AFR[0]  = 0xC00000CC;  /* Обновляет регистр GPIOE->AFR[0] указанным значением или маской */
  GPIOE->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOE->AFR[1] указанным значением или маской */
  /* Configure PEx pins in Alternate function mode */
  GPIOE->MODER   = 0xAAAA800A;  /* Обновляет регистр GPIOE->MODER указанным значением или маской */
  /* Configure PEx pins speed to 50 MHz */
  GPIOE->OSPEEDR = 0xAAAA800A;  /* Обновляет регистр GPIOE->OSPEEDR указанным значением или маской */
  /* Configure PEx pins Output type to push-pull */
  GPIOE->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOE->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PEx pins */
  GPIOE->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOE->PUPDR указанным значением или маской */

  /* Connect PFx pins to FMC Alternate function */
  GPIOF->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOF->AFR[0] указанным значением или маской */
  GPIOF->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOF->AFR[1] указанным значением или маской */
  /* Configure PFx pins in Alternate function mode */
  GPIOF->MODER   = 0xAA800AAA;  /* Обновляет регистр GPIOF->MODER указанным значением или маской */
  /* Configure PFx pins speed to 50 MHz */
  GPIOF->OSPEEDR = 0xAA800AAA;  /* Обновляет регистр GPIOF->OSPEEDR указанным значением или маской */
  /* Configure PFx pins Output type to push-pull */
  GPIOF->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOF->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PFx pins */
  GPIOF->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOF->PUPDR указанным значением или маской */

  /* Connect PGx pins to FMC Alternate function */
  GPIOG->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOG->AFR[0] указанным значением или маской */
  GPIOG->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOG->AFR[1] указанным значением или маской */
  /* Configure PGx pins in Alternate function mode */
  GPIOG->MODER   = 0xAAAAAAAA;  /* Обновляет регистр GPIOG->MODER указанным значением или маской */
  /* Configure PGx pins speed to 50 MHz */
  GPIOG->OSPEEDR = 0xAAAAAAAA;  /* Обновляет регистр GPIOG->OSPEEDR указанным значением или маской */
  /* Configure PGx pins Output type to push-pull */
  GPIOG->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOG->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PGx pins */
  GPIOG->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOG->PUPDR указанным значением или маской */

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F469xx) || defined(STM32F479xx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
  /* Connect PHx pins to FMC Alternate function */
  GPIOH->AFR[0]  = 0x00C0CC00;  /* Обновляет регистр GPIOH->AFR[0] указанным значением или маской */
  GPIOH->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOH->AFR[1] указанным значением или маской */
  /* Configure PHx pins in Alternate function mode */
  GPIOH->MODER   = 0xAAAA08A0;  /* Обновляет регистр GPIOH->MODER указанным значением или маской */
  /* Configure PHx pins speed to 50 MHz */
  GPIOH->OSPEEDR = 0xAAAA08A0;  /* Обновляет регистр GPIOH->OSPEEDR указанным значением или маской */
  /* Configure PHx pins Output type to push-pull */
  GPIOH->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOH->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PHx pins */
  GPIOH->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOH->PUPDR указанным значением или маской */

  /* Connect PIx pins to FMC Alternate function */
  GPIOI->AFR[0]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOI->AFR[0] указанным значением или маской */
  GPIOI->AFR[1]  = 0x00000CC0;  /* Обновляет регистр GPIOI->AFR[1] указанным значением или маской */
  /* Configure PIx pins in Alternate function mode */
  GPIOI->MODER   = 0x0028AAAA;  /* Обновляет регистр GPIOI->MODER указанным значением или маской */
  /* Configure PIx pins speed to 50 MHz */
  GPIOI->OSPEEDR = 0x0028AAAA;  /* Обновляет регистр GPIOI->OSPEEDR указанным значением или маской */
  /* Configure PIx pins Output type to push-pull */
  GPIOI->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOI->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PIx pins */
  GPIOI->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOI->PUPDR указанным значением или маской */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx || STM32F469xx || STM32F479xx */

/*-- FMC Configuration -------------------------------------------------------*/
  /* Enable the FMC interface clock */
  RCC->AHB3ENR |= 0x00000001;  /* Обновляет регистр RCC->AHB3ENR указанным значением или маской */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB3ENR, RCC_AHB3ENR_FMCEN);  /* Вычисляет tmp по выражению справа */

  /* Configure and enable SDRAM bank1 */
#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  FMC_Bank5_6->SDCR[0] = 0x00001954;  /* Обновляет регистр FMC_Bank5_6->SDCR[0] указанным значением или маской */
#else  /* Выбирает альтернативную конфигурацию */
  FMC_Bank5_6->SDCR[0] = 0x000019E4;  /* Обновляет регистр FMC_Bank5_6->SDCR[0] указанным значением или маской */
#endif /* STM32F446xx */
  FMC_Bank5_6->SDTR[0] = 0x01115351;  /* Обновляет регистр FMC_Bank5_6->SDTR[0] указанным значением или маской */

  /* SDRAM initialization sequence */
  /* Clock enable command */
  FMC_Bank5_6->SDCMR = 0x00000011;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Delay */
  for (index = 0; index<1000; index++);  /* Повторяет блок с заданным счётчиком и условием: (index = 0; index<1000; index++); */

  /* PALL command */
  FMC_Bank5_6->SDCMR = 0x00000012;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Auto refresh command */
#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  FMC_Bank5_6->SDCMR = 0x000000F3;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
#else  /* Выбирает альтернативную конфигурацию */
  FMC_Bank5_6->SDCMR = 0x00000073;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
#endif /* STM32F446xx */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* MRD register program */
#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  FMC_Bank5_6->SDCMR = 0x00044014;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
#else  /* Выбирает альтернативную конфигурацию */
  FMC_Bank5_6->SDCMR = 0x00046014;  /* Обновляет регистр FMC_Bank5_6->SDCMR указанным значением или маской */
#endif /* STM32F446xx */
  tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  timeout = 0xFFFF;  /* Вычисляет timeout по выражению справа */
  while((tmpreg != 0) && (timeout-- > 0))  /* Повторяет блок, пока условие истинно: ((tmpreg != 0) && (timeout-- > 0)) */
  {  /* Открывает тело функции SystemInit_ExtMemCtl */
    tmpreg = FMC_Bank5_6->SDSR & 0x00000020;  /* Вычисляет tmpreg по выражению справа */
  }  /* Закрывает функции while */

  /* Set refresh count */
  tmpreg = FMC_Bank5_6->SDRTR;  /* Вычисляет tmpreg по выражению справа */
#if defined(STM32F446xx)  /* Компилирует ветку при выполнении условия defined(STM32F446xx) */
  FMC_Bank5_6->SDRTR = (tmpreg | (0x0000050C<<1));  /* Обновляет регистр FMC_Bank5_6->SDRTR указанным значением или маской */
#else  /* Выбирает альтернативную конфигурацию */
  FMC_Bank5_6->SDRTR = (tmpreg | (0x0000027C<<1));  /* Обновляет регистр FMC_Bank5_6->SDRTR указанным значением или маской */
#endif /* STM32F446xx */

  /* Disable write protection */
  tmpreg = FMC_Bank5_6->SDCR[0];  /* Вычисляет tmpreg по выражению справа */
  FMC_Bank5_6->SDCR[0] = (tmpreg & 0xFFFFFDFF);  /* Обновляет регистр FMC_Bank5_6->SDCR[0] указанным значением или маской */
#endif /* DATA_IN_ExtSDRAM */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx || STM32F446xx || STM32F469xx || STM32F479xx */

#if defined(STM32F405xx) || defined(STM32F415xx) || defined(STM32F407xx) || defined(STM32F417xx)\
 || defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)\
 || defined(STM32F469xx) || defined(STM32F479xx) || defined(STM32F412Zx) || defined(STM32F412Vx)  /* Продолжает вычисление условия или выражения с предыдущей строки */

#if defined(DATA_IN_ExtSRAM)  /* Компилирует ветку при выполнении условия defined(DATA_IN_ExtSRAM) */
/*-- GPIOs Configuration -----------------------------------------------------*/
   /* Enable GPIOD, GPIOE, GPIOF and GPIOG interface clock */
  RCC->AHB1ENR   |= 0x00000078;  /* Обновляет регистр RCC->AHB1ENR указанным значением или маской */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN);  /* Вычисляет tmp по выражению справа */

  /* Connect PDx pins to FMC Alternate function */
  GPIOD->AFR[0]  = 0x00CCC0CC;  /* Обновляет регистр GPIOD->AFR[0] указанным значением или маской */
  GPIOD->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOD->AFR[1] указанным значением или маской */
  /* Configure PDx pins in Alternate function mode */
  GPIOD->MODER   = 0xAAAA0A8A;  /* Обновляет регистр GPIOD->MODER указанным значением или маской */
  /* Configure PDx pins speed to 100 MHz */
  GPIOD->OSPEEDR = 0xFFFF0FCF;  /* Обновляет регистр GPIOD->OSPEEDR указанным значением или маской */
  /* Configure PDx pins Output type to push-pull */
  GPIOD->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOD->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PDx pins */
  GPIOD->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOD->PUPDR указанным значением или маской */

  /* Connect PEx pins to FMC Alternate function */
  GPIOE->AFR[0]  = 0xC00CC0CC;  /* Обновляет регистр GPIOE->AFR[0] указанным значением или маской */
  GPIOE->AFR[1]  = 0xCCCCCCCC;  /* Обновляет регистр GPIOE->AFR[1] указанным значением или маской */
  /* Configure PEx pins in Alternate function mode */
  GPIOE->MODER   = 0xAAAA828A;  /* Обновляет регистр GPIOE->MODER указанным значением или маской */
  /* Configure PEx pins speed to 100 MHz */
  GPIOE->OSPEEDR = 0xFFFFC3CF;  /* Обновляет регистр GPIOE->OSPEEDR указанным значением или маской */
  /* Configure PEx pins Output type to push-pull */
  GPIOE->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOE->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PEx pins */
  GPIOE->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOE->PUPDR указанным значением или маской */

  /* Connect PFx pins to FMC Alternate function */
  GPIOF->AFR[0]  = 0x00CCCCCC;  /* Обновляет регистр GPIOF->AFR[0] указанным значением или маской */
  GPIOF->AFR[1]  = 0xCCCC0000;  /* Обновляет регистр GPIOF->AFR[1] указанным значением или маской */
  /* Configure PFx pins in Alternate function mode */
  GPIOF->MODER   = 0xAA000AAA;  /* Обновляет регистр GPIOF->MODER указанным значением или маской */
  /* Configure PFx pins speed to 100 MHz */
  GPIOF->OSPEEDR = 0xFF000FFF;  /* Обновляет регистр GPIOF->OSPEEDR указанным значением или маской */
  /* Configure PFx pins Output type to push-pull */
  GPIOF->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOF->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PFx pins */
  GPIOF->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOF->PUPDR указанным значением или маской */

  /* Connect PGx pins to FMC Alternate function */
  GPIOG->AFR[0]  = 0x00CCCCCC;  /* Обновляет регистр GPIOG->AFR[0] указанным значением или маской */
  GPIOG->AFR[1]  = 0x000000C0;  /* Обновляет регистр GPIOG->AFR[1] указанным значением или маской */
  /* Configure PGx pins in Alternate function mode */
  GPIOG->MODER   = 0x00085AAA;  /* Обновляет регистр GPIOG->MODER указанным значением или маской */
  /* Configure PGx pins speed to 100 MHz */
  GPIOG->OSPEEDR = 0x000CAFFF;  /* Обновляет регистр GPIOG->OSPEEDR указанным значением или маской */
  /* Configure PGx pins Output type to push-pull */
  GPIOG->OTYPER  = 0x00000000;  /* Обновляет регистр GPIOG->OTYPER указанным значением или маской */
  /* No pull-up, pull-down for PGx pins */
  GPIOG->PUPDR   = 0x00000000;  /* Обновляет регистр GPIOG->PUPDR указанным значением или маской */

/*-- FMC/FSMC Configuration --------------------------------------------------*/
  /* Enable the FMC/FSMC interface clock */
  RCC->AHB3ENR         |= 0x00000001;  /* Обновляет регистр RCC->AHB3ENR указанным значением или маской */

#if defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx)  /* Компилирует ветку при выполнении условия defined(STM32F427xx) || defined(STM32F437xx) || defined(STM32F429xx) || defined(STM32F439xx) */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB3ENR, RCC_AHB3ENR_FMCEN);  /* Вычисляет tmp по выражению справа */
  /* Configure and enable Bank1_SRAM2 */
  FMC_Bank1->BTCR[2]  = 0x00001011;  /* Обновляет регистр FMC_Bank1->BTCR[2] указанным значением или маской */
  FMC_Bank1->BTCR[3]  = 0x00000201;  /* Обновляет регистр FMC_Bank1->BTCR[3] указанным значением или маской */
  FMC_Bank1E->BWTR[2] = 0x0fffffff;  /* Обновляет регистр FMC_Bank1E->BWTR[2] указанным значением или маской */
#endif /* STM32F427xx || STM32F437xx || STM32F429xx || STM32F439xx */
#if defined(STM32F469xx) || defined(STM32F479xx)  /* Компилирует ветку при выполнении условия defined(STM32F469xx) || defined(STM32F479xx) */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB3ENR, RCC_AHB3ENR_FMCEN);  /* Вычисляет tmp по выражению справа */
  /* Configure and enable Bank1_SRAM2 */
  FMC_Bank1->BTCR[2]  = 0x00001091;  /* Обновляет регистр FMC_Bank1->BTCR[2] указанным значением или маской */
  FMC_Bank1->BTCR[3]  = 0x00110212;  /* Обновляет регистр FMC_Bank1->BTCR[3] указанным значением или маской */
  FMC_Bank1E->BWTR[2] = 0x0fffffff;  /* Обновляет регистр FMC_Bank1E->BWTR[2] указанным значением или маской */
#endif /* STM32F469xx || STM32F479xx */
#if defined(STM32F405xx) || defined(STM32F415xx) || defined(STM32F407xx)|| defined(STM32F417xx)\
   || defined(STM32F412Zx) || defined(STM32F412Vx)  /* Продолжает вычисление условия или выражения с предыдущей строки */
  /* Delay after an RCC peripheral clock enabling */
  tmp = READ_BIT(RCC->AHB3ENR, RCC_AHB3ENR_FSMCEN);  /* Вычисляет tmp по выражению справа */
  /* Configure and enable Bank1_SRAM2 */
  FSMC_Bank1->BTCR[2]  = 0x00001011;  /* Обновляет регистр FSMC_Bank1->BTCR[2] указанным значением или маской */
  FSMC_Bank1->BTCR[3]  = 0x00000201;  /* Обновляет регистр FSMC_Bank1->BTCR[3] указанным значением или маской */
  FSMC_Bank1E->BWTR[2] = 0x0FFFFFFF;  /* Обновляет регистр FSMC_Bank1E->BWTR[2] указанным значением или маской */
#endif /* STM32F405xx || STM32F415xx || STM32F407xx || STM32F417xx || STM32F412Zx || STM32F412Vx */

#endif /* DATA_IN_ExtSRAM */
#endif /* STM32F405xx || STM32F415xx || STM32F407xx || STM32F417xx || STM32F427xx || STM32F437xx ||\
          STM32F429xx || STM32F439xx || STM32F469xx || STM32F479xx || STM32F412Zx || STM32F412Vx  */
  (void)(tmp);  /* Продолжает вычисление условия или выражения с предыдущей строки */
}  /* Закрывает функции SystemInit_ExtMemCtl */
#endif /* DATA_IN_ExtSRAM && DATA_IN_ExtSDRAM */
/**
  * @}
  */

/**
  * @}
  */

/**
  * @}
  */
