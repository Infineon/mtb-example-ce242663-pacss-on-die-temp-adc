/******************************************************************************
 * File Name: main.c
 *
 * Description: PACSS ADC on-die temperature measurement.
 *              Measures on-die temperature using DCHAN2 with the internal
 *              temperature sensor (ratiometric 1x/9x current method).
 *              The measurement cycle consists of 4 states:
 *                1. RESISTOR_1X: 1x current through internal resistor
 *                2. RESISTOR_9X: 9x current through internal resistor
 *                   -> Current ratio is calculated from these two states.
 *                3. VBE_1X: 1x current through internal PNP transistor
 *                4. VBE_9X: 9x current through internal PNP transistor
 *                   -> Die temperature is calculated from delta VBE.
 *              The current ratio is measured once at startup, and the
 *              die temperature is continuously measured and printed
 *              to the terminal every 500 ms.
 *
 * Related Document: See README.md
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Include header files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <stdio.h>

/******************************************************************************
 * Macros
 *****************************************************************************/
/* 25 degrees Celsius in Q12.20: 25 << 20 */
#define ROOM_TEMPERATURE (0x01900000)

/* 5 degrees Celsius in Q12.20: 5 << 20 */
#define FIVE_DEGREES_C_FIXED (0x00500000)

/* Divisor to convert Q12.20 fixed-point to float: 2^20 */
#define FIXED_TO_FLOAT (1048576.0F)

/* Temperature sensor enable delay in microseconds */
#define TEMPERATURE_ENABLE_DELAY_US (1000U)

#define DELAY_500_MS (500U)

/* Temperature sensor settling delay in microseconds */
#define TEMPERATURE_SENSOR_DELAY_US (10U)

/* Number of samples to average for die temperature */
#define MOV_AVG_SAMPLES (8U)

/* Used to update ADC result on terminal screen */
const char clear_screen_sequence[] = "\x1B[2J\x1B[H";

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
/* Die temperature measurement state machine */
typedef enum
{
    DIE_TEMP_STATE_RESISTOR_1X = 0, /* Current ratio: 1x current through resistor */
    DIE_TEMP_STATE_RESISTOR_9X,     /* Current ratio: 9x current through resistor */
    DIE_TEMP_STATE_VBE_1X,          /* Die temp: 1x current through PNP transistor */
    DIE_TEMP_STATE_VBE_9X,          /* Die temp: 9x current through PNP transistor */
} die_temp_state_t;

/* Moving average structure */
typedef struct
{
    bool isFirstSample;
    uint32_t idx;
    int32_t samples[MOV_AVG_SAMPLES];
} moving_avg_t;

/******************************************************************************
 * Global Variables
 *****************************************************************************/
/* ADC data valid flag set by DCHAN2 ISR */
static volatile bool g_dataValid = false;

/* Temperature tracking for calibration */
static int32_t g_previousTemperature = ROOM_TEMPERATURE;
static int32_t g_nextTemperature = ROOM_TEMPERATURE;

/******************************************************************************
 * Static Variables
 *****************************************************************************/
/* Die temperature configuration structures (initialized from SFLASH) */
static cy_stc_dsadc_temperature_config_t g_dieTempOneConfig =
{
    .current = 0b1,
    .bipolar = 0xF,
    .currentSource = CY_DSADC_TEMPERATURE_CURRENT_SOURCE_SRSS,
    .loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_RESISTOR
};

static cy_stc_dsadc_temperature_config_t g_dieTempUnitConfig =
{
    .current = 0b111111111,
    .bipolar = 0xF,
    .currentSource = CY_DSADC_TEMPERATURE_CURRENT_SOURCE_SRSS,
    .loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_RESISTOR
};

/* Gain level config for DCHAN2 (1.0x gain, DR=64) */
static cy_stc_dsadc_gain_level_config_t g_unityGainConfig;

/* Shift amount to scale ADC result to 29-bit width */
static uint8_t g_dieTempShift = 0U;

/* Intermediate measurement values */
static int32_t g_dieTempOne = 0;

/* Moving average for temperature */
static moving_avg_t g_movingAverage =
{
    .isFirstSample = true,
    .idx = 0,
    .samples = {0}
};

/******************************************************************************
 * DCHAN2 Interrupt Configuration
 *****************************************************************************/
static cy_stc_sysint_t dchan2IntrConfig =
{
    .intrSrc = (IRQn_Type)pacss_interrupts_dch_2_IRQn,
    .intrPriority = 2U,
};

/******************************************************************************
 * Static Function Prototypes
 *****************************************************************************/
static void Dchan2_ISR(void);
static void Init_Dchan2_Interrupt(void);
static void Init_Die_Temp_Sensor(void);
static void Set_Die_Temp_Channel_Config(die_temp_state_t state);
static int32_t GetConversion(void);
static int32_t Calculate_Moving_Average(moving_avg_t *average, int32_t result);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *  System entrance point. Measures on-die temperature using PACSS DSADC
 *  with the internal temperature sensor (ratiometric 1x/9x current method).
 *
 *  Measurement cycle (4 states):
 *    1. RESISTOR_1X : Measure voltage across internal resistor with 1x current
 *    2. RESISTOR_9X : Measure voltage across internal resistor with 9x current
 *                     -> Calculate current ratio
 *    3. VBE_1X      : Measure VBE of internal PNP transistor with 1x current
 *    4. VBE_9X      : Measure VBE of internal PNP transistor with 9x current
 *                     -> Calculate die temperature from delta VBE
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;
    int32_t dieTempOneCounts = 0;
    int32_t dieTempUnitCounts = 0;
    uint32_t currentRatio = 0;

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize the device and board peripherals
     * PACSS block initialized in the function with the configuration
     * by following the startup sequence
     */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Init UART for retarget-io to show results on terminal */
    cy_stc_scb_uart_context_t uartContext;
    Cy_SCB_UART_Init(CYBSP_UART_HW, &CYBSP_UART_config, &uartContext);
    Cy_SCB_UART_Enable(CYBSP_UART_HW);
    cy_retarget_io_init(CYBSP_UART_HW);

    printf("\r\n--- On-Die Temperature Measurement ---\r\n");

    /* Initialize DCHAN2 interrupt to receive data-valid notifications */
    Init_Dchan2_Interrupt();

    /* Calibrate DCHAN2 gain assuming the initial on-die temperature is 25 deg C */
    Cy_DSADC_CalibrateAchan1_ExtTempTrim(PACSS_DCHAN2, ROOM_TEMPERATURE);

    /* Initialize die temperature configs and enable temperature sensor */
    Init_Die_Temp_Sensor();

    /*
     * --- Step 1: Measure current ratio (done once at startup) ---
     * The current ratio (9x / 1x) through the internal resistor compensates
     * for the mismatch between the 1x and 9x current sources.
     * This ratio is reused in every subsequent die temperature calculation.
     */

    /* Load SFLASH calibration data for resistor measurement into config structs */
    Cy_DSADC_InitializeDieTempConfigs(&g_dieTempOneConfig,
                                      &g_dieTempUnitConfig,
                                      CY_DSADC_TEMPERATURE_CONFIG_PRIMARY,
                                      CY_DSADC_TEMPERATURE_MEASUREMENT_RESISTOR);

    /* Wait for sensor to settle after configuration change */
    Cy_SysLib_DelayUs(TEMPERATURE_ENABLE_DELAY_US);

    /* Measure voltage across internal resistor with 1x current */
    Set_Die_Temp_Channel_Config(DIE_TEMP_STATE_RESISTOR_1X);
    dieTempOneCounts = GetConversion();

    /* Measure voltage across internal resistor with 9x current */
    Set_Die_Temp_Channel_Config(DIE_TEMP_STATE_RESISTOR_9X);
    dieTempUnitCounts = GetConversion();

    /* Calculate the 9x/1x current ratio (Q20.12 fixed-point, divide by 4096 for float) */
    currentRatio = Cy_DSADC_CalcCurrentRatio(dieTempOneCounts << CY_DSADC_DIE_TEMP_SHIFT_DCHAN2,
                                             dieTempUnitCounts << CY_DSADC_DIE_TEMP_SHIFT_DCHAN2);

    printf("\r\nInitial Current Ratio (9x/1x): %.2f\r\n", (float32_t)currentRatio / 4096.0F);

    /*
     * --- Step 2: Prepare for continuous VBE (transistor) measurement ---
     * Load SFLASH calibration data for transistor measurement.
     * The main loop will repeatedly measure VBE with 1x and 9x currents
     * and compute delta-VBE to derive the die temperature.
     */
    Cy_DSADC_InitializeDieTempConfigs(&g_dieTempOneConfig,
                                      &g_dieTempUnitConfig,
                                      CY_DSADC_TEMPERATURE_CONFIG_PRIMARY,
                                      CY_DSADC_TEMPERATURE_MEASUREMENT_TRANSISTOR);

    /* Wait for sensor to settle after configuration change */
    Cy_SysLib_DelayUs(TEMPERATURE_ENABLE_DELAY_US);

    /*
     * --- Step 3: Continuous die temperature measurement loop ---
     * Each iteration measures VBE with 1x and 9x currents, computes
     * delta-VBE to derive the die temperature, and applies a moving
     * average filter for stability. If the averaged temperature drifts
     * more than 5 deg C from the last calibration point the ADC gain
     * is re-calibrated automatically.
     */
    for (;;)
    {
        Cy_SysLib_Delay(DELAY_500_MS);
        printf(clear_screen_sequence);
        printf("\r\nInitial Current Ratio (9x/1x): %.2f\r\n", (float32_t)currentRatio / 4096.0F);

        int32_t rawResult;

        /* --- VBE_1X: Measure VBE of PNP transistor with 1x current --- */
        {
            Set_Die_Temp_Channel_Config(DIE_TEMP_STATE_VBE_1X);
            rawResult = GetConversion();

            /* Shift raw result to 29-bit signed width expected by CalcDieTemp */
            g_dieTempOne = rawResult << g_dieTempShift;
        }

        /* --- VBE_9X: Measure VBE of PNP transistor with 9x current --- */
        {
            Set_Die_Temp_Channel_Config(DIE_TEMP_STATE_VBE_9X);
            rawResult = GetConversion();

            /* Shift raw result to 29-bit signed width expected by CalcDieTemp */
            int32_t dieTempUnit = rawResult << g_dieTempShift;

            /* Calculate die temperature (Q12.20 fixed-point) from delta VBE:
             *   T = f(VBE_9x - VBE_1x, currentRatio)
             */
            int32_t temperatureFixed = Cy_DSADC_CalcDieTemp(g_dieTempOne,
                                                            dieTempUnit,
                                                            currentRatio,
                                                            CY_DSADC_TEMPERATURE_CONFIG_PRIMARY);

            if (temperatureFixed != 0)
            {
                /* Convert Q12.20 fixed-point to float for display */
                float temperature = (float)temperatureFixed / FIXED_TO_FLOAT;

                /* Apply moving average filter to reduce noise */
                int32_t avgFixed = Calculate_Moving_Average(&g_movingAverage, temperatureFixed);
                float avgTemperature = (float)avgFixed / FIXED_TO_FLOAT;

                /* Store averaged temperature for re-calibration check below */
                g_nextTemperature = avgFixed;

                printf("Die Temp                     : %.2f [deg C]\r\n", temperature);
                printf("Die Temp Average (%d samples) : %.2f [deg C]\r\n", MOV_AVG_SAMPLES, avgTemperature);
            }
        }

        /* Re-calibrate ADC gain if temperature drifts more than 5 degrees Celsius
         * from the last calibration point to maintain measurement accuracy.
         */
        if ((g_nextTemperature > (g_previousTemperature + FIVE_DEGREES_C_FIXED)) ||
            (g_nextTemperature < (g_previousTemperature - FIVE_DEGREES_C_FIXED)))
        {
            g_previousTemperature = g_nextTemperature;
            printf("\r\nTemperature changed by 5 deg C; Re-calibrating...\r\n");
            Cy_DSADC_CalibrateAchan1_ExtTempTrim(PACSS_DCHAN2, g_nextTemperature);
        }
    }
}

/******************************************************************************
 * Function Name: Dchan2_ISR
 ******************************************************************************
 * Summary:
 *  DCHAN2 interrupt handler. Sets flag when new ADC data is available.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Dchan2_ISR(void)
{
    uint32_t intrStatus = Cy_DSADC_GetInterruptStatus(PACSS_DCHAN2);
    if (CY_DSADC_DCHAN_INTR_DATA_VAL == (CY_DSADC_DCHAN_INTR_DATA_VAL & intrStatus))
    {
        g_dataValid = true;
    }
    Cy_DSADC_ClearInterrupt(PACSS_DCHAN2, CY_DSADC_DCHAN_INTR_DATA_VAL);
}

/******************************************************************************
 * Function Name: Init_Dchan2_Interrupt
 ******************************************************************************
 * Summary:
 *  Initialize DCHAN2 interrupt for diagnostic/temperature measurement.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Init_Dchan2_Interrupt(void)
{
    (void)Cy_SysInt_Init(&dchan2IntrConfig, &Dchan2_ISR);
    NVIC_ClearPendingIRQ(dchan2IntrConfig.intrSrc);
    NVIC_EnableIRQ(dchan2IntrConfig.intrSrc);
    Cy_DSADC_SetInterruptMask(PACSS_DCHAN2, CY_DSADC_DCHAN_INTR_DATA_VAL);
}

/******************************************************************************
 * Function Name: Init_Die_Temp_Sensor
 ******************************************************************************
 * Summary:
 *  Initialize die temperature sensor configuration from SFLASH calibration
 *  data, calculate the shift for 29-bit scaling, and enable the sensor.
 *****************************************************************************/
static void Init_Die_Temp_Sensor(void)
{
    /* Initialize gain level config from Device Configurator generated config */
    g_unityGainConfig = DCHAN2_channel_gain_lvl_config;

    /* Calculate die-temp shift from DCHAN2 max count.
     * Cy_DSADC_CalcCurrentRatio / CalcDieTemp expect 29-bit signed input.
     */
    {
        uint32_t maxCount = Cy_DSADC_CalcMaxCount(&DCHAN2_channel_config);
        CY_ASSERT(maxCount > 0U);
        CY_ASSERT(maxCount <= (1UL << 28U));
        const uint32_t target = 1UL << 28U;
        g_dieTempShift = 0U;
        while ((g_dieTempShift < 28U) &&
               (maxCount <= (target >> (g_dieTempShift + 1U))))
        {
            g_dieTempShift++;
        }
    }

    /* Enable the on-die temperature sensor */
    Cy_DSADC_EnableTemperature(PACSS_MMIO);

    /* Wait for sensor to settle */
    Cy_SysLib_DelayUs(TEMPERATURE_ENABLE_DELAY_US);
}

/******************************************************************************
 * Function Name: Set_Die_Temp_Channel_Config
 ******************************************************************************
 * Summary:
 *  Configure DCHAN2 input pins and references for the given measurement state.
 *
 * Parameters:
 *  state - The die temperature measurement state
 *
 * Return:
 *  none
 *
 *****************************************************************************/
static void Set_Die_Temp_Channel_Config(die_temp_state_t state)
{
    /* Apply unity gain config */
    Cy_DSADC_ConfigureGainLevel(PACSS_DCHAN2, &g_unityGainConfig);

    switch (state)
    {
    case DIE_TEMP_STATE_RESISTOR_1X:
        /* 1x current, resistor load for current ratio calibration */
        g_dieTempOneConfig.loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_RESISTOR;
        Cy_DSADC_InitTemperature(PACSS_MMIO, &g_dieTempOneConfig);
        Cy_SysLib_DelayUs(TEMPERATURE_SENSOR_DELAY_US);
        /* OCOR enabled, GCOR disabled (gain cancels in ratio) */
        Cy_DSADC_EnableOffsetCorrection(PACSS_DCHAN2);
        Cy_DSADC_DisableGainCorrection(PACSS_DCHAN2);
        break;

    case DIE_TEMP_STATE_RESISTOR_9X:
        /* 9x current, resistor load for current ratio calibration */
        g_dieTempUnitConfig.loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_RESISTOR;
        Cy_DSADC_InitTemperature(PACSS_MMIO, &g_dieTempUnitConfig);
        Cy_SysLib_DelayUs(TEMPERATURE_SENSOR_DELAY_US);
        /* OCOR enabled, GCOR disabled */
        Cy_DSADC_EnableOffsetCorrection(PACSS_DCHAN2);
        Cy_DSADC_DisableGainCorrection(PACSS_DCHAN2);
        break;

    case DIE_TEMP_STATE_VBE_1X:
        /* 1x current, PNP transistor for VBE measurement */
        g_dieTempOneConfig.loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_PNP;
        Cy_DSADC_InitTemperature(PACSS_MMIO, &g_dieTempOneConfig);
        Cy_SysLib_DelayUs(TEMPERATURE_SENSOR_DELAY_US);
        /* Internal temp sensor calibrated without OCOR/GCOR */
        Cy_DSADC_DisableGainCorrection(PACSS_DCHAN2);
        Cy_DSADC_DisableOffsetCorrection(PACSS_DCHAN2);
        break;

    case DIE_TEMP_STATE_VBE_9X:
        /* 9x current, PNP transistor for VBE measurement */
        g_dieTempUnitConfig.loadMode = CY_DSADC_TEMPERATURE_LOAD_MODE_PNP;
        Cy_DSADC_InitTemperature(PACSS_MMIO, &g_dieTempUnitConfig);
        Cy_SysLib_DelayUs(TEMPERATURE_SENSOR_DELAY_US);
        /* Internal temp sensor calibrated without OCOR/GCOR */
        Cy_DSADC_DisableGainCorrection(PACSS_DCHAN2);
        Cy_DSADC_DisableOffsetCorrection(PACSS_DCHAN2);
        break;

    default:
        CY_ASSERT(0);
        break;
    }
}

/******************************************************************************
 * Function Name: GetConversion
 ******************************************************************************
 * Summary:
 *  Blocking helper: kicks off one ACHAN1 conversion, waits for the DCHAN2
 *  data-valid interrupt flag, and returns the raw ADC result.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int32_t  Raw ADC result from DCHAN2
 *
 *****************************************************************************/
static int32_t GetConversion(void)
{
    Cy_DSADC_StartConversionAchan(PACSS_ACHAN1);

    /* Wait for first conversion to finish */
    while (g_dataValid != true)
    {
    }
    g_dataValid = false;

    return Cy_DSADC_GetResult(PACSS_DCHAN2);
}

/******************************************************************************
 * Function Name: Calculate_Moving_Average
 ******************************************************************************
 * Summary:
 *  Computes a moving average over the last MOV_AVG_SAMPLES samples.
 *
 * Parameters:
 *  average - Pointer to the moving average structure
 *  result  - The latest sample to include in the average
 *
 * Return:
 *  int32_t  The moving average of the last MOV_AVG_SAMPLES samples
 *
 *****************************************************************************/
static int32_t Calculate_Moving_Average(moving_avg_t *average, int32_t result)
{
    if (average->isFirstSample)
    {
        average->isFirstSample = false;
        for (uint32_t i = 0; i < MOV_AVG_SAMPLES; i++)
        {
            average->samples[i] = result;
        }
    }
    else
    {
        average->samples[average->idx] = result;
        average->idx = (average->idx + 1) % MOV_AVG_SAMPLES;
    }

    int64_t sum = 0;
    for (uint32_t j = 0; j < MOV_AVG_SAMPLES; j++)
    {
        sum += average->samples[j];
    }
    return (int32_t)(sum / MOV_AVG_SAMPLES);
}

/* [] END OF FILE */
