#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>

//RGB LED used for interaction with plotImage Python code
#include <leds.h>

#include "process_image.h"
#include "main.h"

static float distance_cm = 0;
static uint16_t line_position = IMAGE_BUFFER_SIZE/2;	//middle
	
static uint32_t intensities[3] = {0, 0, 0};// 32 car pire des cas: intensité vert=[111111] pendant 640 bits <=> (2^7-1)*640 <=> 17bits needed
static uint8_t max_3_intensities = 0;


// Extracts only the red pixels by default
// But the color can be changed with plotImage Python code
static color_detection_t detect_color = RED_COLOR;

//semaphore
static BSEMAPHORE_DECL(image_ready_sem, TRUE);

/*
 *  Returns the line's width extracted from the image buffer given
 *  Returns 0 if line not found
 */

uint32_t vabs_32b(uint32_t x, uint32_t y){
	if(((x-y)>>7) == 1){
		return (y-x);
	}
	return (x-y);
}

uint8_t max3(uint32_t tab[]){
	if(tab[0]>tab[1] && tab[0]>tab[2])
	{
		return 0;
	}
	else if (tab[1]>tab[0] && tab[1]>tab[2])
	{
		return 1;
	}
	else if (tab[2]>tab[0] && tab[2]>tab[1])
	{
		return 2;
	}
	else{
		return 8; //il y a une égalité OU une erreur de calcul
	}

}

void moyenne_intensities(uint16_t nb_pixels){ //ATTENTION, nb tot de pixels vaut max (2^7 - 1)

	intensities[0] = (intensities[0]/nb_pixels);
	intensities[1] = (intensities[1]/nb_pixels);
	intensities[2] = (intensities[2]/nb_pixels);
}

void annule_intensities(void){ //ATTENTION, nb tot de pixels vaut max (2^7 - 1)

	intensities[0] = 0;
	intensities[1] = 0;
	intensities[2] = 0;
}

bool probably_white(void){

	if((intensities[0] >= SEUIL_RED) && (intensities[1] >= SEUIL_GREEN) && (intensities[2] >= SEUIL_BLUE)){
		return true;
	}
	return false;
}

bool probably_flou(void){

	if( (vabs_32b(intensities[0], intensities[1]) <= SEUIL_DIFFERENCE) 
		&& (vabs_32b(intensities[0], intensities[2]) <= SEUIL_DIFFERENCE) 
		&& (vabs_32b(intensities[1], intensities[2]) <= SEUIL_DIFFERENCE) ){
		return true;
	}
	return false;
}

uint16_t extract_line_width(uint8_t *buffer){

	uint16_t i = 0, begin = 0, end = 0, width = 0;
	uint8_t stop = 0, wrong_line = 0, line_not_found = 0;
	uint32_t mean = 0;

	static uint16_t last_width = PXTOCM/GOAL_DISTANCE;

	//performs an average
	for(uint16_t i = 0 ; i < IMAGE_BUFFER_SIZE ; i++){
		mean += buffer[i];
	}
	mean /= IMAGE_BUFFER_SIZE;

	do{
		wrong_line = 0;
		//search for a begin
		while(stop == 0 && i < (IMAGE_BUFFER_SIZE - WIDTH_SLOPE))
		{ 
			//the slope must at least be WIDTH_SLOPE wide and is compared
		    //to the mean of the image
		    if(buffer[i] > mean && buffer[i+WIDTH_SLOPE] < mean)
		    {
		        begin = i;
		        stop = 1;
		    }
		    i++;
		}
		//if a begin was found, search for an end
		if (i < (IMAGE_BUFFER_SIZE - WIDTH_SLOPE) && begin)
		{
		    stop = 0;
		    
		    while(stop == 0 && i < IMAGE_BUFFER_SIZE)
		    {
		        if(buffer[i] > mean && buffer[i-WIDTH_SLOPE] < mean)
		        {
		            end = i;
		            stop = 1;
		        }
		        i++;
		    }
		    //if an end was not found
		    if (i > IMAGE_BUFFER_SIZE || !end)
		    {
		        line_not_found = 1;
		    }
		}
		else//if no begin was found
		{
		    line_not_found = 1;
		}

		//if a line too small has been detected, continues the search
		if(!line_not_found && (end-begin) < MIN_LINE_WIDTH){
			i = end;
			begin = 0;
			end = 0;
			stop = 0;
			wrong_line = 1;
		}
	}while(wrong_line);

	if(line_not_found){
		begin = 0;
		end = 0;
		width = last_width;
	}else{
		last_width = width = (end - begin);
		line_position = (begin + end)/2; //gives the line position.
	}

	//sets a maximum width or returns the measured width
	if((PXTOCM/width) > MAX_DISTANCE){
		return PXTOCM/MAX_DISTANCE;
	}else{
		return width;
	}
}

static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	//Takes pixels 0 to IMAGE_BUFFER_SIZE of the lines USED_LINE and USED_LINE + 1 (minimum 2 lines because reasons)
	po8030_advanced_config(FORMAT_RGB565, 0, USED_LINE, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
	dcmi_prepare();

    while(1){
        //starts a capture
		dcmi_capture_start();
		//waits for the capture to be done
		wait_image_ready();
		//signals an image has been captured
		chBSemSignal(&image_ready_sem);
    }
}

static THD_WORKING_AREA(waProcessImage, 1024);
static THD_FUNCTION(ProcessImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	uint8_t *img_buff_ptr;
	uint8_t image[IMAGE_BUFFER_SIZE] = {0};
	uint16_t lineWidth = 0;

	bool send_to_computer = true;

    while(1){
    	//waits until an image has been captured
        chBSemWait(&image_ready_sem);
		//gets the pointer to the array filled with the last image in RGB565    
		img_buff_ptr = dcmi_get_last_image_ptr();

		switch (detect_color) {
			case RED_COLOR:
				toggle_rgb_led(USED_RGB_LED, RED_LED, INTENSITY_RGB_LED);
				//Extracts only the red pixels
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					//extracts 5 MSbits of the MSbyte (First byte in big-endian format)
					//takes nothing from the second byte
					image[i/2] = (uint8_t)img_buff_ptr[i] & 0xF8;
				}
				break;
			case GREEN_COLOR:
				toggle_rgb_led(USED_RGB_LED, GREEN_LED, INTENSITY_RGB_LED);
				//Extracts only the green pixels
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					//extracts 3 LSbits of the first byte and the 3 MSbits of second byte
					image[i/2] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5 )
							   + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
				}
				break;
			case BLUE_COLOR:
				toggle_rgb_led(USED_RGB_LED, BLUE_LED, INTENSITY_RGB_LED);
				//Extracts only the blue pixels
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
					//extracts 5 LSbits of the LSByte (Second byte in big-endian format)
					//and rescale to 8 bits
					//takes nothing from the first byte
					image[i/2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
				}
				break;
			case DETECT_BIGGEST_INTENSITY:
				for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){

					intensities[0] += (uint8_t)img_buff_ptr[i] & 0xF8;
					intensities[1] += (((uint8_t)img_buff_ptr[i] & 0x07) << 5 ) + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
					intensities[2] += ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
				}
				moyenne_intensities(IMAGE_BUFFER_SIZE);
				
				if(probably_white()){
					chprintf((BaseSequentialStream *) &SD3, "\n\n-----WHITE----\n\n");		
				}else if(probably_flou()){
					chprintf((BaseSequentialStream *) &SD3, "\n\n------------FLOU\n\n", intensities[0]);
				}else{
					max_3_intensities = max3(intensities);
					switch(max_3_intensities){
						case 8:
							chprintf((BaseSequentialStream *) &SD3, "\n\n erreur dans boucle for \n\n");
							break;
						case 0:
							chprintf((BaseSequentialStream *) &SD3, "\n\n RED \n\n");
							break;
						case 1:
							chprintf((BaseSequentialStream *) &SD3, "\n\n 		GREEN \n\n");
							break;
						case 2:
							chprintf((BaseSequentialStream *) &SD3, "\n\n				 BLUE \n\n");
							break;
					}
					annule_intensities();
				}
		chThdSleepMilliseconds(200);
		}

		//search for a line in the image and gets its width in pixels
		lineWidth = extract_line_width(image);

		//converts the width into a distance between the robot and the camera
		if(lineWidth){
			distance_cm = PXTOCM/lineWidth;
		}

		if(send_to_computer){
			//sends to the computer the image
			//SendUint8ToComputer(image, IMAGE_BUFFER_SIZE);
		}
		//invert the bool
		send_to_computer = !send_to_computer;
    }
}

float get_distance_cm(void){
	return distance_cm;
}

uint16_t get_line_position(void){
	return line_position;
}

void process_image_start(void){
	chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
	chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}

void select_color_detection(color_detection_t choice_detect_color){
	// Set off the RGB LED
	set_rgb_led(USED_RGB_LED, 0, 0, 0);
	detect_color = choice_detect_color;
}