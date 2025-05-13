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
#include <sensors/VL53L0X/VL53L0X.h>
#include <sdio.h>
#include <audio/audio_thread.h>
#include <audio/play_melody.h>
#include <audio/play_sound_file.h>
#include <button.h>

//mini commit pour l'interface graphique: nouvelle identification flag, pas encore opti

// In order to be able to use the RGB LEDs and User button
// These funtcions are handled by the ESP32 and the communication with the uC is done via SPI
#include <spi_comm.h>

#include "main.h"
#include "movement.h"
#include "process_image.h"
#include "fsm.h"
#include "animation.h"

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
	po8030_set_awb(0);
	po8030_set_rgb_gain(77, 80, 101);
	//inits the motors
	motors_init();

	//starts RGB LEDS and User button managment
	spi_comm_start();

	//starts DAC
	dac_start();

	//starts sd card module
	sdio_start();
    sdio_connect();

	//starts audio modules
	playMelodyStart();
	playSoundFileStart();

	//sets volume
	setSoundFileVolume(CURRENT_VOLUME);

	//init color detection mode: see process_image.h for values
	//the color detection can be controled from plotImage Python code
	//select_color_detection(BLUE_COLOR);

	//enable motors by default. Can be chnaged from plotImage Python code
	set_enabled_motors(true);

	//stars the threads for the pi regulator and the processing of the image
	VL53L0X_start();
	ManagerFSM_start();
	SearchFlag_start();
	FinishRota_start();
	PrepareNext_start();
	process_image_start();
	//turnAround_start();
	animation_start();
	set_current_state(IDLE);


    /* Infinite loop: used here for handling control commands sent from plotImage Python code */
    while (1) {
			
		if(get_current_state()==IDLE){
			chprintf((BaseSequentialStream *) &SD3, "\n\n ready new flag  \n\n");
			
			if (button_is_pressed()) {

				chSysLock();
				set_current_state(PREPARE_NEXT_DETECTION);
				chSysUnlock();
			}
		}

		chBSemSignal(&verifystate);
		chThdYield(); 
    }
}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void)
{
    chSysHalt("Stack smashing detected");
}
