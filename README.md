# PSOC&trade; 4 HV: PACSS on-die temperature measurement

This code example demonstrates on-die temperature measurement using the precision analog channel subsystem (PACSS) delta-V<sub>BE</sub> method on the PSOC&trade; 4 HVPA family devices.

The application measures a 9x/1x current ratio through an internal calibration resistor once at startup, then it continuously measures the on-die temperature by comparing the base-emitter voltage (V<sub>BE</sub>) of an internal PNP transistor at two current levels (1x and 9x). Results are printed to the terminal every 500 ms with an 8-sample moving average for noise reduction. The ADC gain is automatically re-calibrated when the temperature drifts by more than 5°C from the last calibration point.

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce242663-pacss-on-die-temp-adc)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDI2NjMiLCJTcGVjIE51bWJlciI6IjAwMi00MjY2MyIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IFBBQ1NTIG9uLWRpZSB0ZW1wZXJhdHVyZSBtZWFzdXJlbWVudCIsInJpZCI6InNvcmEuc2F0b0BpbmZpbmVvbi5jb20iLCJEb2MgdmVyc2lvbiI6IjEuMC4wIiwiRG9jIExhbmd1YWdlIjoiRW5nbGlzaCIsIkRvYyBEaXZpc2lvbiI6Ik1DRCIsIkRvYyBCVSI6IkFVVE8iLCJEb2MgRmFtaWx5IjoiQVVUTyBQU09DIn0=)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.7 or later (tested with v3.7)
- Board support package (BSP) minimum required version: 3.1.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/design-resources/finder-selection-tools/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`
- [PSOC&trade; 4 HVPA-144K Evaluation Kit](https://www.infineon.com/evaluation-board/KIT-PSOC4-HVPA-144K-LITE) (`KIT_PSOC4-HVPA-144K_LITE`)


## Hardware setup

This example uses the board's default configuration. No additional hardware setup is required.

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[PACSS on-die temperature measurement](https://github.com/Infineon/mtb-example-ce242663-pacss-on-die-temp-adc)" application with the desired name "PACSS_ondie_temp" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce242663-pacss-on-die-temp-adc --user-app-name PACSS_ondie_temp --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf).

</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect the board to your PC using the provided USB cable through the KitProg3 USB connector

2. Open a terminal program and select the KitProg3 COM port. Set the serial port parameters to 8N1 and 115200 baud

3. Program the board using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE.

   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
   </details>

4. After programming, the application starts automatically. Confirm that the current ratio and die temperature measurement results are displayed on the terminal output every 500 ms. The following measurements are displayed:

   - **Current ratio (9x/1x)**: Measured once at startup. Ideally close to 9.0
   - **Die Temp**: Instantaneous on-die temperature (°C)
   - **Die Temp Average (8 samples)**: Moving-averaged on-die temperature (°C)

   **Figure 1. Die temperature results in terminal output**

   ![](images/terminal_ondie_temp_result.png)

5. The die temperature should reflect the actual on-chip temperature. If the die temperature changes by 5°C from the previous calibration point, ADC gain calibration is automatically re-executed and a re-calibration message is displayed in the terminal


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

### Software flow

- For the PACSS block initialization, consider the correct startup sequence, which is described in the "Startup timing requirements" section of the architecture reference manual. The `Cy_DSADC_Init()` function initializes sequencer, ACHAN, DCHAN, and other PACSS functions with correct startup sequence and is called in the `cybsp_init()` function in the *main.c* file for this code example
<br>

- After initialization, the DCHAN2 interrupt is enabled to signal when a conversion result is available. The DCHAN2 gain is calibrated at the assumed initial on-die temperature of 25°C using the `Cy_DSADC_CalibrateAchan1_ExtTempTrim()` function
<br>

- The `Init_Die_Temp_Sensor()` function initializes the die temperature sensor. It copies the DCHAN2 gain level configuration from the Device Configurator output, calculates the bit-shift needed to scale ADC results to the 29-bit signed width expected by the PDL die temperature functions (`Cy_DSADC_CalcCurrentRatio()` and `Cy_DSADC_CalcDieTemp()`), and enables the on-die temperature sensor via `the Cy_DSADC_EnableTemperature()` function
<br>

### Delta-V<sub>BE</sub> measurement method

The on-die temperature sensor uses the delta-V<sub>BE</sub> method, a standard CMOS technique for measuring die temperature. The measurement requires four ADC conversions across two phases:

**Phase 1: Current ratio calibration (at startup)**

Two ADC measurements through an internal 5 k&ohm; calibration resistor at different current levels (1x = 9.6 &mu;A and 9x = 86.4 &mu;A) determine the actual current ratio. This compensates for the mismatch between the 1x and 9x current sources. GCOR (gain correction) is disabled during these measurements because gain error cancels out in the ratio; OCOR (offset correction) remains enabled for accuracy.

```
Cy_DSADC_InitializeDieTempConfigs(..., CY_DSADC_TEMPERATURE_MEASUREMENT_RESISTOR)
  → Measure with 1x current (RESISTOR_1X) → dieTempOneCounts
  → Measure with 9x current (RESISTOR_9X) → dieTempUnitCounts
  → currentRatio = Cy_DSADC_CalcCurrentRatio(dieTempOneCounts, dieTempUnitCounts)
```

**Phase 2: Continuous VBE measurement (main loop, every 500 ms)**

Two ADC measurements of the base-emitter voltage (V<sub>BE</sub>) of an internal PNP transistor at 1x and 9x current levels. The difference (&Delta;V<sub>BE</sub>) is proportional to absolute temperature. Both GCOR and OCOR are disabled for these measurements, as the internal temperature sensor has its own calibration data stored in SFlash.

```
Cy_DSADC_InitializeDieTempConfigs(..., CY_DSADC_TEMPERATURE_MEASUREMENT_TRANSISTOR)
  → Measure V_BE with 1x current (VBE_1X) → vbeOne
  → Measure V_BE with 9x current (VBE_9X) → vbeUnit
  → temperatureQ12_20 = Cy_DSADC_CalcDieTemp(vbeOne, vbeUnit, currentRatio, PRIMARY)
```

The `Cy_DSADC_CalcDieTemp()` function applies a 2nd-order polynomial using factory calibration coefficients from SFlash to convert the normalized &Delta;V<sub>BE</sub> into temperature in Q12.20 fixed-point format (divide by 2<sup>20</sup> to obtain °C as a float).

**Figure 2. On-die temperature measurement state machine**

![](images/on_die_temp_state_machine.png)

> **Note:** As shown in **Figure 2**, the RESISTOR_1X and RESISTOR_9X are executed once at startup for current ratio calibration, while VBE_1X and VBE_9X run continuously in the main loop.


### Moving average filter

An 8-sample moving average filter is applied to the calculated die temperature to reduce measurement noise and provide stable temperature tracking. The `Calculate_Moving_Average()` function maintains a circular buffer of the last 8 temperature results and returns the arithmetic mean.


### Auto re-calibration

In the main loop, the moving-averaged die temperature is compared against the previous calibration point. If the temperature changes by more than 5°C, the `Cy_DSADC_CalibrateAchan1_ExtTempTrim()` function is called to re-calibrate the DCHAN2 gain and offset correction values using the updated die temperature. This ensures that ADC accuracy is maintained across operating temperature variations.


### Resources and settings

**Table 1. Application resources**

Resource |  Alias/object     |    Purpose
:------- | :------------    | :------------
UART     | CYBSP_UART | UART object used for monitoring die temperature results on terminal
PACSS    | PACSS (ACHAN1 / DCHAN2) | Delta-Sigma ADC to measure on-die temperature via internal temperature sensor

<br>


## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br>[AN230370](https://documentation.infineon.com/psoc4atv/docs/ukh1669348716746) – Precision analog channel subsystem in PSOC&trade; 4 HVPA family <br>[AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301) <br> [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE242663* – *PSOC&trade; 4 HV: PACSS on-die temperature measurement*

 Version | Description of change
 ------- | ---------------------
 1.0.0   | New code example

<br>

All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches ("Security Breaches"), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.