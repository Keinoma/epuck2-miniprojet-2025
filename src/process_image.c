#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>

#include "process_image.h"
#include "main.h"


static float distance_cm = 0;

//semaphore
static BSEMAPHORE_DECL(image_ready_sem, TRUE);

static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	//Takes pixels 0 to IMAGE_BUFFER_SIZE of the lines USED_LINE and USED_LINE + 1 (minimum 2 lines because reasons)
	po8030_advanced_config(FORMAT_RGB565, 0, USED_LINE, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT); ///////////////////sinon, se met en mode set_stream
	dcmi_prepare();
	systime_t laps_de_temps;

    while(1){
        //starts a capture
		laps_de_temps = chVTGetSystemTime();
		dcmi_capture_start();
		//waits for the capture to be done
		wait_image_ready();
		//signals an image has been captured
		chBSemSignal(&image_ready_sem);
		laps_de_temps = (chVTGetSystemTime() - laps_de_temps);
    }
}


static THD_WORKING_AREA(waProcessImage, 1024);
static THD_FUNCTION(ProcessImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	uint8_t *img_buff_ptr;
	uint8_t image[IMAGE_BUFFER_SIZE] = {0}; // que pour le green
	uint8_t depot; 

    while(1){
    	//waits until an image has been captured
        chBSemWait(&image_ready_sem);
		//gets the pointer to the array filled with the last image in RGB565    
		img_buff_ptr = dcmi_get_last_image_ptr();

		for(int i=0 ; i<640 ; i++){
			/* 
			//pour le red
			image[i] = img_buff_ptr[i*2];
			image[i] &= 0b11111000;
			image[i] >>=3;
			*/

			
			//pour le green
			image[i] = img_buff_ptr[i*2];
			image[i] <<= 3;
			image[i] &= 0b00111000; //mais balec car le fait automatiquement pdt le décalage
			depot = img_buff_ptr[i*2 +1];
			depot >>=5;
			image[i] |= depot;
		

			/* 
			//pour le blue
			image[i] = img_buff_ptr[i*2 +1];
			image[i] &= 0b00011111;
			*/
		}

		SendUint8ToComputer(image, 640);
    }
}

float get_distance_cm(void){
	return distance_cm;
}

void process_image_start(void){
	chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
	chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}