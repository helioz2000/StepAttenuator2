/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/*
 * SERVICE MODE
 * ============
 * This operation mode allows testing of each individual attenuator pad
 *
 * Wiring to J5 (MI2955 header):
 * +5V pin 5/7/9
 * GND pin 2
 * 6 buttons connected between GND and
 * pin 1 - 40dB_A_IN   Button 1
 * pin 3 - 40dB_A_OUT  Button 2
 * pin 4 - 20dB_IN     Button 3
 * pin 6 - 20dB_OUT    Button 4
 * pin 8 - 40dB_B_IN   Button 5
 * pin 10 -40dB_B_OUT  Button 6
 *
 * Wiring to STM32 MCU for text output to a 3.3V to USB Converter
 * pin 19 - USART1 TX
 * pin 21 - USART1 RX (Not required, leave disconnected)
 * !! Note: Using a 5V TTL converter/USB the RX input should be able to read the
 * !! 3V3 signal from the MCU.
 * !! Do not connect the convert TX signal to USART1 RX unless you fit a V-Divider to
 * !! drop the voltage to 3.3V divider with 1K8/3K3 resistors will work
 *
 * Service Mode Operation
 * ----------------------
 * 1) Hold in B1 and B2 to enable
 *    service mode
 * 2) Apply power to the board
 * 3) Wait for text to appear on the serial interface
 * 4) Release all buttons
 * Service mode is now enabled with the following functions
 * B1 - Increment attenuation value by 20dB
 * B2 - Decrement attenuation value by 20dB
 * B3 - index to next pad
 * B4 - index to previous pad
 * To end service mode power cycle the board
 *
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <stdbool.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define VERSION_MAJOR 1
#define VERSION_MINOR 0
#define RF_RELAY_LATCHING	// comment out if the RF relay is not latching
#define SERVICE_SIGNAL_DEBOUNCE 350 // [ms] debounce time for Service Mode signals
#define RELAY_ON 0b10
#ifdef RF_RELAY_LATCHING
#define RELAY_OFF 0b01
#else
#define RELAY_OFF 0b00
#endif
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t relay_states[2] = {0,0};		// Shift register output state to drive relays

// Volatile declaration for access in ISR and main program
volatile bool Att40A_state = false;
volatile bool Att40B_state = false;
volatile bool Att20_state = false;
volatile bool AttStateChanged = false;
volatile bool ServiceMode = false;				// Service mode for manual control
volatile bool ServiceModeValueInc = false;			// Service mode value increment
volatile bool ServiceModeValueDec = false;			// Service mode value decrement
volatile bool ServiceModePadInc = false;			// Service mode pad increment
volatile bool ServiceModePadDec = false;			// Service mode pad decrement

uint8_t ServicePad = 1;			// Select which pad is switched on/off in service mode

int ServiceValue = 0;
volatile uint32_t ServiceLast_exti_time = 0;
/*
 * This matrix represents the attenuation settings for each of the 5 pads
 * in the attenuation circuit.
 * 1 = pad is active
 */
const bool ATTENUATOR_MATRIX[6][5] = {
    { 0, 0, 0, 0, 0},  // 0dB
    { 0, 0, 1, 0, 0},  // 20dB
    { 1, 0, 0, 0, 1},  // 40dB
    { 1, 0, 1, 0, 1},  // 60dB
    { 1, 1, 1, 0, 1},  // 80dB
    { 1, 1, 1, 1, 1}   // 100dB
};

bool ServicePadState[5] = {0,0,0,0,0};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
  * @brief  Redirects standard output (printf) to the USART1 peripheral.
  * @param  file: Not used in this implementation.
  * @param  ptr: Pointer to the string buffer to transmit.
  * @param  len: Length of the string data to transmit.
  * @retval Number of characters transmitted.
  */
int _write(int file, char *ptr, int len)
{
  // External reference to the UART handle generated by CubeMX
  extern UART_HandleTypeDef huart1;

  // Transmit data over USART1 with a safe 100ms timeout window
  HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);

  return len;
}

/**
 * @brief  Print service mode selected attenuator
 */
void print_service_pad_state(void)
{
	printf("U7: %X U8: %X\r\n", relay_states[1], relay_states[0]);
	printf("Pad1: %d Pad2: %d, Pad3: %d, Pad4:%d, Pad5: %d\r\n", ServicePadState[0], ServicePadState[1],ServicePadState[2],ServicePadState[3],ServicePadState[4]);
  int att = 0;
	for (int x=0; x<5; x++) {
  	if (ServicePadState[x]) {
  		att+=20;
  	}
  }
	printf("Attenuation: %ddB\r\n", att);
}

/**
 * @brief  Handle button interrupt in service mode
 */
void HAL_GPIO_EXTI_ServiceMode(uint16_t GPIO_Pin){
  uint32_t current_time = HAL_GetTick();
  // debounce service mode signals by ignoring signals for debounce time
  if ((current_time - ServiceLast_exti_time) < SERVICE_SIGNAL_DEBOUNCE) return;

  if (GPIO_Pin == ATT40A_IN_Pin)
  {
	  ServiceModeValueInc = true;
  } else if (GPIO_Pin == ATT40A_OUT_Pin)
  {
	  ServiceModeValueDec = true;
  } else if (GPIO_Pin == ATT20_IN_Pin)
  {
	  ServiceModePadInc = true;
  } else if (GPIO_Pin == ATT20_OUT_Pin)
  {
	  ServiceModePadDec = true;
  }

  ServiceLast_exti_time = HAL_GetTick();
}

/**
 * @brief  Callback when attenuator setting inputs change
 */
void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
  if (!ServiceMode) {
	if (GPIO_Pin == ATT40A_IN_Pin)
	{
		if (Att40A_state != true) AttStateChanged = true;
	    Att40A_state = true;
	} else if (GPIO_Pin == ATT40A_OUT_Pin)
	{
	    if (Att40A_state != false) AttStateChanged = true;
	    Att40A_state = false;
	} else if (GPIO_Pin == ATT20_IN_Pin)
	{
		if (Att20_state != true) AttStateChanged = true;
	    Att20_state = true;
	} else if (GPIO_Pin == ATT20_OUT_Pin)
	{
		if (Att20_state != false) AttStateChanged = true;
		Att20_state = false;
	} else if (GPIO_Pin == ATT40B_IN_Pin)
	{
		if (Att40B_state != true) AttStateChanged = true;
		Att40B_state = true;
	} else if (GPIO_Pin == ATT40B_OUT_Pin)
	{
		if (Att40B_state != false) AttStateChanged = true;
		Att40B_state = false;
	}
  } else {	// Service mode active
	  HAL_GPIO_EXTI_ServiceMode(GPIO_Pin);
  }
}

/**
 * @brief	Put MCU into stop mode until wake up by External Interrupt
 * @note	Upon wake up the MCU executes the ISR before code resumption
 */
void MCU_stop()
{
	/* Clear any pending flags and prepare for sleep */
	// It is good practice to wait for any signals to be fully released
	// so you don't instantly re-wake up from a lingering touch.
	HAL_Delay(500);

	/* ENTER DEEP SLEEP (STOP MODE) */
	/* This command drops current consumption to micro-amps.
       Execution pauses here until PB0-PB5 triggers an interrupt. */
	HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);

	/* When execution resumes after MCU stop, the interrupt service routine (ISR)
	 * will be executed before resuming execution at this point */

	/* IMPORTANT: RESTORE SYSTEM CLOCKS IMMEDIATELY AFTER WAKING UP */
	/* When waking from STOP mode, the STM32G0 always defaults back to
	   its internal HSI clock (16 MHz) and disables your high-speed PLL.
	   You must call this function to safely rebuild your clock tree back to
	   your configured speed (e.g., 64 MHz). */
	SystemClock_Config();

    /* Handle any post-wakeup operations */
	// Code here executes immediately after the clock is restored

}

/**
  * @brief  Drive all bypass relays to their set state.
  * @note   If the relays are latching in both states, they require only a short
  *         pulse to drive from one position to the other
  */
void drive_relays()
{
  // Shift 16 bits into the shift registers
  HAL_SPI_Transmit(&hspi1, relay_states, 2, HAL_MAX_DELAY);

  // Pulse RCLK to latch physical outputs
  HAL_GPIO_WritePin(RCLK_GPIO_Port, RCLK_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(RCLK_GPIO_Port, RCLK_Pin, GPIO_PIN_RESET);

  // Enable outputs to drive relays
  HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_RESET);
#ifdef RF_RELAY_LATCHING
  HAL_Delay(10);	// allow replays to change state
  // Return outputs to High-Z (no drive)
  HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_SET);
#endif

}

/**
  * @brief  Set attenuator pad on / off
  * @param padNum: Pad to change [1-5]
  * @param state: New pad state, true = pad enabled, false = pad bypassed
  * @retval: True on success
  */
bool attenuator_set_pad(uint8_t padNum, bool state)
{
	// check for valid pad number
	if ((padNum < 1) || (padNum > 5)) return false;
	uint8_t newStateBits = state ? RELAY_ON : RELAY_OFF;
	uint8_t bitPos = 255;

	// Bit position for each pad (2 bits per pad)
	switch (padNum) {
	case 1:
		bitPos = 0;
		break;
	case 2:
		bitPos = 2;
		break;
	case 3:
		bitPos = 4;
		break;
	case 4:
		bitPos = 6;
		break;
	case 5:		// Pad 5 is in a different byte
		bitPos = 255;
		break;
	}
	if (bitPos == 255) {	// Pad 5
		relay_states[0] = newStateBits << 6;
	} else {	// Pad 1 - 4
		// Clear the 2 target bits using AND with an inverted mask (0x03 = 0b00000011)
		relay_states[1] &= ~(0x03 << bitPos);
		// Set the new state using OR (masking new_val with 0x03 prevents accidental overflow)
		relay_states[1] |= ((newStateBits & 0x03) << bitPos);
	}

	return true;
}

/**
  * @brief  Set attenuator pads to correct value
  * @param attValue: attenuator total attenuation in dB
  */
void attenuator_set_pads(int attValue) {
	// Possible values: 0, 20, 40, 60, 80, 100
	// Convert to array index 0,1,2,3,4,5
	int attIndex = attValue/20;

	// Attenuator Pad 5
	attenuator_set_pad(5, ATTENUATOR_MATRIX[attIndex][4]);

	// Attenuator Pad 4
	attenuator_set_pad(4, ATTENUATOR_MATRIX[attIndex][3]);

	// Attenuator Pad 3
	attenuator_set_pad(3, ATTENUATOR_MATRIX[attIndex][2]);

	// Attenuator Pad 2
	attenuator_set_pad(2, ATTENUATOR_MATRIX[attIndex][1]);

	// Attenuator Pad 1
	attenuator_set_pad(1, ATTENUATOR_MATRIX[attIndex][0]);

	drive_relays();
}

/**
  * @brief  Set attenuation in accordance with attenuator state
  */
void attenuator_set(void)
{
	int attValue = 0;
	// Calculate total attenuation
	if (Att40A_state) attValue += 40;
	if (Att40B_state) attValue += 40;
	if (Att20_state) attValue += 20;
	// set all attenuator pads
	attenuator_set_pads(attValue);
#ifdef DEBUG
	printf("Attenuation setpoint: %d dB\r\n", attValue);
#endif
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART1_UART_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  // Switch Output Enable (OE) to high so relays are not powered
  // Note OE is active LOW
  HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_SET);

  printf("Omniphase Pty Ltd\r\nStep Attenuator V%d.%d\r\n", VERSION_MAJOR, VERSION_MINOR);
#ifdef DEBUG
  printf("DEBUG compile - please download release version\r\n");
#endif
#ifndef RF_RELAY_LATCHING
  printf("Non-");
#endif
  printf("Latching RF Relay\r\n");

  // Check for service mode (ATT40A_IN and ATT40A_OUT activated [low])
  // Other inputs to select attenuator pad to test
  if (HAL_GPIO_ReadPin(ATT40A_IN_GPIO_Port, ATT40A_IN_Pin) == GPIO_PIN_RESET)
  {
	printf( "B1 detected\r\n");
    if (HAL_GPIO_ReadPin(ATT40A_OUT_GPIO_Port, ATT40A_OUT_Pin) == GPIO_PIN_RESET)
    {
      printf( "B2 detected\r\n");
      ServiceMode = true;
      printf("Service Mode selected - release buttons\r\n");
	    // set all attenuator pads to 0dB
	    attenuator_set_pads(0);
    }
    // Wait for service mode trigger to be released
    while (1)
    {
      if (HAL_GPIO_ReadPin(ATT40A_IN_GPIO_Port, ATT40A_IN_Pin) == GPIO_PIN_SET) {
    	  if (HAL_GPIO_ReadPin(ATT40A_OUT_GPIO_Port, ATT40A_OUT_Pin) == GPIO_PIN_SET) {
    		break;
    	  }
      }
    }
    print_service_pad_state();
    printf(" Service\r\n");
    HAL_Delay(200); 	// Let inputs settle.
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
  	/*
	relay_states[0] = 0b10100000; // U8 output state
	relay_states[1] = 0b00000101; // U7 output state
	drive_relays();

	HAL_Delay(10000);
	relay_states[0] = 0b00000101; // U8 output state
	relay_states[1] = 0b10100000; // U7 output state
	drive_relays();
*/
	if (!ServiceMode)
	// Normal operation mode
	{
		// change attenuator setting
		if (AttStateChanged)
		{
		  attenuator_set();
		  AttStateChanged = false;
#ifdef DEBUG
		  printf("40dB A: %d, 20dB: %d, 40dB B: %d\r\n", Att40A_state, Att20_state, Att40B_state);
#endif
		}
#ifdef DEBUG
		// Don't stop the CPU in DEBUG mode
#else
		MCU_stop();
#endif
	} else
	// Service Mode
	{
	  if (ServiceModeValueInc) {
	  	attenuator_set_pad(ServicePad, 1);
	  	drive_relays();
	  	printf ("Service: Pad %d ON\r\n", ServicePad);
	  	ServicePadState[ServicePad-1] = 1;
	  	print_service_pad_state();
	  }
	  if (ServiceModeValueDec) {
	  	attenuator_set_pad(ServicePad, 0);
	  	drive_relays();
	  	printf ("Service: Pad %d OFF\r\n", ServicePad);
	  	ServicePadState[ServicePad-1] = 0;
	  	print_service_pad_state();
	  }
	  if (ServiceModePadInc) {
	  	if (ServicePad <= 4) ServicePad ++;
	  	ServiceModePadInc = false;
	  	printf ("Service: Pad %d selected\r\n", ServicePad);
	  }
	  if (ServiceModePadDec) {
	  	if (ServicePad <= 1) ServicePad --;
	  	ServiceModePadDec = false;
	  	printf ("Service: Pad %d selected\r\n", ServicePad);
	  }

		HAL_Delay(10);
	}



    /* USER CODE END WHILE */


    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
