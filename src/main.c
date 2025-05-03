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
#include <audio/play_sound_file.h>
#include <audio/play_melody.h>
#include <audio/audio_thread.h>
#include <button.h>


// In order to be able to use the RGB LEDs and User button
// These funtcions are handled by the ESP32 and the communication with the uC is done via SPI
#include <spi_comm.h>

#include "main.h"
#include "pi_regulator.h"
#include "process_image.h"
#include "fsm.h"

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


static systime_t tim1 = 0;
static systime_t tim2 = 0;

int main(void)
{
    halInit();
    chSysInit();
    mpu_init();

    serial_start();
    usb_start();
    dcmi_start();
	po8030_start();
	motors_init();
	spi_comm_start();

	//init color detection mode: see process_image.h for values
	//the color detection can be controled from plotImage Python code
	//select_color_detection(BLUE_COLOR);

	set_enabled_motors(true);
	VL53L0X_start();
	pi_regulator_start();
	process_image_start();
	//turnAround_start();
	animation_start();
	uint8_t i = 0;
	set_current_state(READY_FOR_NEW_FLAG);


    while (1) {
			
		if(get_current_state()==READY_FOR_NEW_FLAG){
			
			if (i == 0) {
				chprintf((BaseSequentialStream *) &SD3, "\n\n ready new flag  \n\n");
				i++;
			}

			if(each_n_millisec(500)){
				chprintf((BaseSequentialStream *) &SD3, "\n line POS  %d", get_line_position()); 
				chprintf((BaseSequentialStream *) &SD3, "\n line WIDTH  %d", get_line_width()); 
			}

			if (button_is_pressed()) {
				i = 0;
				set_current_state(SEARCH_FLAG);
			}
		}
		chThdYield(); //chThdSleepMilliseconds(200); 
    } 
}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void)
{
    chSysHalt("Stack smashing detected");
}

bool each_n_millisec(uint16_t n){
	tim2 = chVTGetSystemTime();
	if((tim2 - tim1) > MS2ST(n)){
		tim1 = tim2;
		return TRUE;
	}
	return FALSE;
}
