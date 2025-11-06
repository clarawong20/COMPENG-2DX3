/*  COMPENG 2DX3 Final Project
*		Clara Wong
* 	April 1st, 2024
*		main.c
*
*
*		Assumes system clock of 30MHz

*/
#include <stdint.h>
#include "PLL.h"
#include "SysTick.h"
#include "uart.h"
#include "onboardLEDs.h"
#include "tm4c1294ncpdt.h"
#include "VL53L1X_api.h"





#define I2C_MCS_ACK             0x00000008  // Data Acknowledge Enable
#define I2C_MCS_DATACK          0x00000008  // Acknowledge Data
#define I2C_MCS_ADRACK          0x00000004  // Acknowledge Address
#define I2C_MCS_STOP            0x00000004  // Generate STOP
#define I2C_MCS_START           0x00000002  // Generate START
#define I2C_MCS_ERROR           0x00000002  // Error
#define I2C_MCS_RUN             0x00000001  // I2C Master Enable
#define I2C_MCS_BUSY            0x00000001  // I2C Busy
#define I2C_MCR_MFE             0x00000010  // I2C Master Function Enable

#define MAXRETRIES              5           // number of receive attempts before giving up


int status = 0;

void I2C_Init(void){
  SYSCTL_RCGCI2C_R |= SYSCTL_RCGCI2C_R0;           													// activate I2C0
  SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R1;          												// activate port B
  while((SYSCTL_PRGPIO_R&0x0002) == 0){};																		// ready?

    GPIO_PORTB_AFSEL_R |= 0x0C;           																	// 3) enable alt funct on PB2,3       0b00001100
    GPIO_PORTB_ODR_R |= 0x08;             																	// 4) enable open drain on PB3 only

    GPIO_PORTB_DEN_R |= 0x0C;             																	// 5) enable digital I/O on PB2,3
//    GPIO_PORTB_AMSEL_R &= ~0x0C;          																// 7) disable analog functionality on PB2,3

                                                                            // 6) configure PB2,3 as I2C
//  GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R&0xFFFF00FF)+0x00003300;
  GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R&0xFFFF00FF)+0x00002200;    //TED
    I2C0_MCR_R = I2C_MCR_MFE;                      													// 9) master function enable
    I2C0_MTPR_R = 0b0000000000000101000000000111011;                       	// 8) configure for 100 kbps clock (added 8 clocks of glitch suppression ~50ns)
//    I2C0_MTPR_R = 0x3B;                                        						// 8) configure for 100 kbps clock
        
}

//The VL53L1X needs to be reset using XSHUT.  We will use PG0
void PortG_Init(void){
    //Use PortG0
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R6;                // activate clock for Port N
    while((SYSCTL_PRGPIO_R&SYSCTL_PRGPIO_R6) == 0){};    // allow time for clock to stabilize
    GPIO_PORTG_DIR_R &= 0x00;                                        // make PG0 in (HiZ)
  GPIO_PORTG_AFSEL_R &= ~0x01;                                     // disable alt funct on PG0
  GPIO_PORTG_DEN_R |= 0x01;                                        // enable digital I/O on PG0
                                                                                                    // configure PG0 as GPIO
  //GPIO_PORTN_PCTL_R = (GPIO_PORTN_PCTL_R&0xFFFFFF00)+0x00000000;
  GPIO_PORTG_AMSEL_R &= ~0x01;                                     // disable analog functionality on PN0

    return;
}

//XSHUT     This pin is an active-low shutdown input; 
//					the board pulls it up to VDD to enable the sensor by default. 
//					Driving this pin low puts the sensor into hardware standby. This input is not level-shifted.
void VL53L1X_XSHUT(void){
    GPIO_PORTG_DIR_R |= 0x01;                                        // make PG0 out
    GPIO_PORTG_DATA_R &= 0b11111110;                                 //PG0 = 0
    GPIO_PORTF_DATA_R ^= 0b10000;
    SysTick_Wait10ms_30(10);
    GPIO_PORTG_DIR_R &= ~0x01;                                            // make PG0 input (HiZ)
    
}

void PortH_Init(void){
	//Use PortM pins (PM0-PM3) for output (motors)
	SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R7;				// activate clock for Port M
	while((SYSCTL_PRGPIO_R&SYSCTL_PRGPIO_R7) == 0){};	// allow time for clock to stabilize
	GPIO_PORTH_DIR_R |= 0b01111;        								// configure Port M pins (PM0-PM3) as output
  GPIO_PORTH_AFSEL_R &= ~0b01111;     								// disable alt funct on Port M pins (PM0-PM3)
  GPIO_PORTH_DEN_R |= 0b01111;        								// enable digital I/O on Port M pins (PM0-PM3)
																									// configure Port M as GPIO
  //GPIO_PORTM_AMSEL_R &= ~0b01111;     								// disable analog functionality on Port M	pins (PM0-PM3)	
	return;
} 

void PortL_Init(void) {
	//Used for push button (input)
	SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R10;       // activate clock for Port L
	while((SYSCTL_PRGPIO_R&SYSCTL_PRGPIO_R10) == 0){};	// allow time for clock to stabilize
  GPIO_PORTL_DIR_R |= 0b00;												// enable pin as an input
	GPIO_PORTL_DEN_R |= 0b11;        								// enable digital I/O on Port L
	return; 
}

/*
void PortN1_Init(void) {
	//Used for onboard LED (measurement)
	SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R12;
	while((SYSCTL_PRGPIO_R&SYSCTL_PRGPIO_R12) == 0) {};
	GPIO_PORTN_DIR_R = 0b10;												// enable pin as an output
	GPIO_PORTN_DEN_R = 0b10;        								// enable digital I/O on Port N
	return;
}

void PortF4_Init(void) {
	//Used for onboard LED (additional status)
	SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R5;
	while((SYSCTL_PRGPIO_R&SYSCTL_PRGPIO_R5) == 0) {};
	GPIO_PORTN_DIR_R = 0b10000;												// enable pin as an output
	GPIO_PORTN_DEN_R = 0b10000;        								// enable digital I/O on Port F4
	return;
}
*/

void spin(int direction){																// Full step method: 2 phases at a time				
	// CCW
	int delay = 1;
	if(direction == -1) { 
		GPIO_PORTH_DATA_R = 0b1100;
		SysTick_Wait10ms_30(delay);											
		GPIO_PORTH_DATA_R = 0b0110;
		SysTick_Wait10ms_30(delay);
		GPIO_PORTH_DATA_R = 0b0011;
		SysTick_Wait10ms_30(delay);
		GPIO_PORTH_DATA_R = 0b1001;
		SysTick_Wait10ms_30(delay);
	}
	
	// CW
	else if(direction == 1) { 		
		GPIO_PORTH_DATA_R = 0b0011;
		SysTick_Wait10ms_30(delay);											// What if we want to reduce the delay between steps to be less than 10 ms?
		GPIO_PORTH_DATA_R = 0b0110;
		SysTick_Wait10ms_30(delay);
		GPIO_PORTH_DATA_R = 0b1100;
		SysTick_Wait10ms_30(delay);
		GPIO_PORTH_DATA_R = 0b1001;
		SysTick_Wait10ms_30(delay);
		}
}


uint16_t	dev = 0x29;			//address of the ToF sensor as an I2C slave peripheral
//int status=0;


int main(void) {
 	//initialize
	PLL_Init();	
	SysTick_Init();
	onboardLEDs_Init();
	I2C_Init();
	UART_Init();
	PortH_Init();																		// Initialize Port M  (motor)
	PortL_Init();																		// Initialize Port L (button)
	//PortN1_Init();																	// Initialize Port N1 (measurement LED)
	//PortF4_Init();																	// Initialize Port F4 (additional status LED)
	
	uint8_t byteData, sensorState=0, myByteArray[10] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF} , i=0;
  uint16_t wordData;
  uint16_t Distance;
  uint16_t SignalRate;
  uint16_t AmbientRate;
  uint16_t SpadNum; 
  uint8_t RangeStatus;
  uint8_t dataReady;
	uint8_t x = 0;
	
	// ADDED CONSTANTS
	int motorState = 0;
	int direction  = 1; // CW
	int numSteps = 0;
	int numRotations = 0;
	int transmit = 0; // 0 = do not transmit data	

	
	//status = VL53L1X_GetSensorId(dev, &wordData);
	
	// 1 Wait for device booted
	while(sensorState==0){
		status = VL53L1X_BootState(dev, &sensorState);
		SysTick_Wait10ms_30(10);
  }
	FlashAllLEDs(); 
	//UART_printf("ToF Chip Booted!\r\n Please Wait...\r\n");

	
	//status = VL53L1X_ClearInterrupt(dev); /* clear interrupt has to be called to enable next interrupt*/
	
  /* 2 Initialize the sensor with the default setting  */
  status = VL53L1X_SensorInit(dev);
	//Status_Check("SensorInit", status);
	
	
	/* 3 Optional functions to be used to change the main ranging parameters according the application requirements to get the best ranging performances */
	//status = VL53L1X_SetDistanceMode(dev, 2); /* 1=short, 2=long */
  //status = VL53L1X_SetTimingBudgetInMs(dev, 100); /* in ms possible values [20, 50, 100, 200, 500] */
  //status = VL53L1X_SetInterMeasurementInMs(dev, 200); /* in ms, IM must be > = TB */

	// 4 What is missing -- refer to API flow chart
	status = VL53L1X_StartRanging(dev);   // This function has to be called to enable the ranging

	//UART_printf("Device is ready!\r\n");
	//UART_printf("Press button 1 to start/stop the motor\r\n");
	//UART_printf("Press button 2 to take a measurement\r\n");
	
	
	// main loop
	while(1) {
		
			// check button 1 is pressed (button is active low so press = 0 and no press = 1)
			if((GPIO_PORTL_DATA_R&0b11) == 0b10){
				while((GPIO_PORTL_DATA_R&0b11) == 0b10){
					SysTick_Wait10ms_30(10);
				}
				FlashLED3(1);
				motorState = 1 - motorState;
			}
			
			// button 2 is pressed, transmit data
			else if((GPIO_PORTL_DATA_R&0b11) == 0b01){
				while((GPIO_PORTL_DATA_R&0b11) == 0b01){
					SysTick_Wait10ms_30(10);
				}
					FlashLED3(1); 
					transmit = 1-transmit;
					int button_pressed = 0;
					sprintf(printf_buffer, "%u\r\n", button_pressed);
					UART_printf(printf_buffer);
			}
			
			// move one step if rotate is 1
			if(motorState == 1 && numSteps < 512) {
				spin(direction);
				numSteps++;	
				if(numSteps%16 == 0 && transmit == 1) { //change to 8
					// Check if the sensor data is ready
					FlashLED1(1);
					
					// make sure ToF sensor is ready
					while(dataReady == 0) {
						status = VL53L1X_CheckForDataReady(dev, &dataReady);
						VL53L1_WaitMs(dev, 100);
					}
					dataReady = 0;
					// Read the data values from ToF sensor
					status = VL53L1X_GetRangeStatus(dev, &RangeStatus);
					status = VL53L1X_GetDistance(dev, &Distance);
					status = VL53L1X_GetSignalRate(dev, &SignalRate);
					status = VL53L1X_GetAmbientRate(dev, &AmbientRate);
					status = VL53L1X_GetSpadNb(dev, &SpadNum);

					// Clear interrupt
					status = VL53L1X_ClearInterrupt(dev);
					dataReady = 0;

					// Print the resulted readings to UART
					sprintf(printf_buffer, "%u\r\n", Distance);
					UART_printf(printf_buffer);
					numSteps+=1;
				}
			}

			// stop motor, switch directions, move device to scan more of the room
			if (motorState == 1 && numSteps > 512) {
        if (numSteps == 1024) {
            direction *= -1;
            numRotations += 1;
            numSteps = 0;
        } else {
						direction = -1;
            // Keep rotating counterclockwise until the motor returns to its original position
            spin(direction);
            numSteps++;
        }
    }
			
			else{};
		
	}
	UART_printf("Creating 3D Map....\r\n");
	FlashLED3(1);
	VL53L1X_StopRanging(dev);
	return 0;
}