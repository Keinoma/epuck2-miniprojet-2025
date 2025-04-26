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

// Extracts only the red pixels by default
// But the color can be changed with plotImage Python code
static color_detection_t detect_color = RED_COLOR;

//semaphore
static BSEMAPHORE_DECL(image_ready_sem, TRUE);

/*
 *  Returns the line's width extracted from the image buffer given
 *  Returns 0 if line not found
 */

static uint16_t intensities[3] = {0, 0, 0};
static uint32_t mean_intensities[3] = {0, 0, 0}; // uint32_t is enough, ctrl+F in process_image.c "MEAN_BUFFERmax"
static uint8_t max_3_intensities = 0;

static uint16_t scores[3] = {0, 0, 0};
static uint32_t max_3_scores = 0; 	//fonctionne avec uint8_t
									// mais "annonce_max_3()" est fait pour array de uint32_t



/*
uint8_t max3 (uint16_t* tab){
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
*/

uint8_t max3(uint32_t* tab){
	if((tab[0]-THRESHOLD_RED)>tab[1] && (tab[0]-THRESHOLD_RED)>tab[2])
	{
		return 0;
	}
	else if ((tab[1]-THRESHOLD_GREEN)>tab[0] && (tab[1]-THRESHOLD_GREEN)>tab[2])
	{
		return 1;
	}
	else if ((tab[2]-THRESHOLD_BLUE)>tab[0] && (tab[2]-THRESHOLD_BLUE)>tab[1])
	{
		return 2;
	}
	else{
		return 8; //il y a une égalité OU une erreur de calcul
	}

}

void nettoyage_de_printemps(void){

	for(uint8_t i = 0 ; i<NB_COLOURS_DETECTABLE ; i++){
		intensities[i] = 0;
		scores[i] = 0;
		mean_intensities[i] = 0;
	}
	max_3_intensities = 0;
	max_3_scores = 0;
}

void additionne_pour_moyenner(void){
	for(uint8_t i = 0 ; i < NB_COLOURS_DETECTABLE ; i++){
		mean_intensities[i] += intensities[i];
	}

}

void divise_pour_moyenner(void){
	for(uint8_t i = 0 ; i < NB_COLOURS_DETECTABLE ; i++){
		mean_intensities[i] /= MEAN_BUFFERS;
	}
}

void annonce_max_3(uint32_t* tab){
	chprintf((BaseSequentialStream *) &SD3, " RED %d\n", tab[0]);
	chprintf((BaseSequentialStream *) &SD3, " 		GREEN %d\n", tab[1]);
	chprintf((BaseSequentialStream *) &SD3, "				 BLUE %d\n", tab[2]);

	uint8_t max_3 = max3(tab);
	switch(max_3){
		case 8:
			chprintf((BaseSequentialStream *) &SD3, "-----donc jsp-----  \n\n");
			break;
		case 0:
			chprintf((BaseSequentialStream *) &SD3, "-----donc RED----- \n\n\n");
			break;
		case 1:
			chprintf((BaseSequentialStream *) &SD3, "-----donc GREEN----- \n\n\n");
			break;
		case 2:
			chprintf((BaseSequentialStream *) &SD3, "-----donc BLUE----- \n\n\n");
			break;
	}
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
		for(uint8_t j = 0; j<MEAN_BUFFERS; j++){//boucle pour faire une moyenne de couleur sur 4 buffers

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
						// for each pixels: [RRRRRGGG GGGBBBBB]

						// RED: [RRRRR000]
						intensities[0] = (uint8_t)img_buff_ptr[i] & 0xF8;

						// GREEN: [GGGGGG00]
						intensities[1] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5 ) + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);

						// BLUE: [BBBBB00]
						intensities[2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;

						additionne_pour_moyenner();
						// Worst case for mean_intensities[green] = IMAGE_BUFFER_SIZE*MEAN_BUFFER*[111111000]
						// mean_intensities is in uint32_t <=> MEAN_BUFFERmax must be <= ~26'000


																		/*
																		max_3_intensities = max3(intensities);
																		switch(max_3_intensities){
																			case 8:
																				break;
																			case 0:
																				scores[0]++;
																				break;
																			case 1:
																				scores[1]++;
																				break;
																			case 2:
																				scores[2]++;
																				break;
																		}
																		*/
					}
																		/*
																		annonce_max_3(scores);
																		*/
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
		//divise_pour_moyenner();
		annonce_max_3(mean_intensities);
		nettoyage_de_printemps(); //remet à 0 les scores, intensities etc...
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