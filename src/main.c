#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
#include <motors.h>
#include <camera/po8030.h>
#include <chprintf.h>

//test branch 2
//test

// In order to be able to use the RGB LEDs and User button
// These funtcions are handled by the ESP32 and the communication with the uC is done via SPI
#include <spi_comm.h>

#include "main.h"
#include "pi_regulator.h"
#include "process_image.h"

void SendUint8ToComputer(uint8_t* data, uint16_t size) 
{
	chSequentialStreamWrite((BaseSequentialStream *)&SD3, (uint8_t*)"START", 5);
	chSequentialStreamWrite((BaseSequentialStream *)&SD3, (uint8_t*)&size, sizeof(uint16_t));
	chSequentialStreamWrite((BaseSequentialStream *)&SD3, (uint8_t*)data, size);
}

static void serial_start(void)
{
	static SerialConfig ser_cfg = {
	    115200,
	    0,
	    0,
	    0,
	};

	sdStart(&SD3, &ser_cfg); // UART3.
}

int main(void)
{

    halInit();
    chSysInit();
    mpu_init();

    //starts the serial communication
    serial_start();
    //start the USB communication
    usb_start();
    //starts the camera
    dcmi_start();
	po8030_start();
	//inits the motors
	motors_init();

	//starts RGB LEDS and User button managment
	spi_comm_start();

	//init color detection mode: see process_image.h for values
	//the color detection can be controled from plotImage Python code
	select_color_detection(GREEN_COLOR);

	//enable motors by default. Can be chnaged from plotImage Python code
	set_enabled_motors(true);

	//stars the threads for the pi regulator and the processing of the image
	//pi_regulator_start();
	//process_image_start();

    /* Infinite loop: used here for handling control commands sent from plotImage Python code */
	
	chemin test[3];
	test[0].dist=5;
	test[0].rotation=90;	
	test[1].dist=10;
	test[1].rotation=90;
	test[2].dist=5;
	test[2].rotation=90;
    
	while (1) {
		toogle_enabled_motors();
		adri_traduis(test);	
		adri_ordonne(test);
	}
		
}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void)
{
    chSysHalt("Stack smashing detected");
}


void adri_traduis(chemin *given){
	//je lui passe un array de struct[dist ; rotation]
	//le transforme en array de vitesse pr moteurs (-500, 0, 500) ; temps de sleep

	for(uint8_t i=0 ; i<3 ; i++ ){
		//je sais que je vais lui donner un array de taille 3
		given[i].dist/=V;
		given[i].rotation/=VANGU;
	}
}

void adri_ordonne(chemin *translated){

	for(uint8_t i=0 ; i<3 ; i++ ){

		left_motor_set_speed(500);
		right_motor_set_speed(500);
		chThdSleepMilliseconds(translated[i].dist*1000);

			
		left_motor_set_speed(500);
		right_motor_set_speed(-500);
		chThdSleepMilliseconds(translated[i].rotation*1000);
	}

}
