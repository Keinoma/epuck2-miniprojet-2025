#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <sensors/VL53L0X/VL53L0X.h>
#include <leds.h>

//RGB LED used for interaction with plotImage Python code
#include <leds.h>

#include "process_image.h"
#include "pi_regulator.h"
#include "main.h"
#include "fsm.h"

static float distance_cm = 0;
static uint16_t line_position = IMAGE_BUFFER_SIZE/2;	//middle

// Extracts only the red pixels by default
// But the color can be changed with plotImage Python code
/*
static color_detection_t detect_color = RED_COLOR;
*/
static line_selection_t selected_line = TOP_LINE;
static uint16_t selected_line_value = TOP_LINE_VALUE;
static bool detection_envoyable = FALSE;

//semaphore
static BSEMAPHORE_DECL(image_ready_sem, TRUE);
/*
 *  Returns the line's width extracted from the image buffer given
 *  Returns 0 if line not found
 */

static uint16_t intensities[3] = {0, 0, 0};
static uint32_t mean_intensities[3] = {0, 0, 0}; // uint32_t is enough, ctrl+F in process_image.c "MEAN_BUFFERmax"
static uint8_t max_3_intensities = 0;
static uint8_t consistency[CONSISTENT_ENOUGH];
static uint8_t index_consistency = 0;
static uint16_t flag[5] = {0}; //0:red, 1:green, 2:blue, 3:small, 4:idk


uint8_t max3(uint32_t* tab){
	if(tab[0]<THRESHOLD_DIFF && tab[1]<THRESHOLD_DIFF && tab[2]<THRESHOLD_DIFF){
		return TOO_SMALL;	// intensities too small
	}
	else if((tab[0]-THRESHOLD_DIFF)>tab[1] && (tab[0]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_RED;	// it's red
	}
	else if ((tab[1]-THRESHOLD_DIFF)>tab[0] && (tab[1]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_GREEN;	// it's green
	}
	else if ((tab[2]-THRESHOLD_DIFF)>tab[0] && (tab[2]-THRESHOLD_DIFF)>tab[1]) 
	{
		return LINE_IS_BLUE;	// it's blue
	}
	else{
		return I_DONT_KNOW; 	// we have an equality or error
	}
}

void nettoyage_de_printemps(void){
	for(uint8_t i = 0 ; i<NB_COLOURS_DETECTABLE ; i++){
		intensities[i] = 0;
		mean_intensities[i] = 0;
	}
	max_3_intensities = 0;
}

void add_for_average(void){
	for(uint8_t i = 0 ; i < NB_COLOURS_DETECTABLE ; i++){
		mean_intensities[i] += intensities[i];
	}

}

void divise_pour_moyenner(void){
	for(uint8_t i = 0 ; i < NB_COLOURS_DETECTABLE ; i++){
		mean_intensities[i] /= MEAN_BUFFERS;
	}
}

void announce_consistent_result(uint8_t consistent_result){

	switch(consistent_result){

		case I_DONT_KNOW:
			chprintf((BaseSequentialStream *) &SD3, "-----donc jsp-----  \n\n");
			set_rgb_led(LED2, 255, 255, 255);
			break;
		case TOO_SMALL:
			chprintf((BaseSequentialStream *) &SD3, "-----intensités trop faibles-----  \n\n");
			set_rgb_led(LED2, 20, 20, 20);
			break;
		case 0:
			chprintf((BaseSequentialStream *) &SD3, "-----donc RED----- \n\n\n");
			set_rgb_led(LED2, 255, 0, 0);
			break;
		case 1:
			chprintf((BaseSequentialStream *) &SD3, "-----donc GREEN----- \n\n\n");
			set_rgb_led(LED2, 0, 255, 0);
			break;
		case 2:
			chprintf((BaseSequentialStream *) &SD3, "-----donc BLUE----- \n\n\n");
			set_rgb_led(LED2, 0, 0, 255);
			break;
	}
}

void announce_flag(void){
	if(flag[MID_LINE] == LINE_IS_RED){
		chprintf((BaseSequentialStream *) &SD3, "GREENLAND\n"); 
		return;
	}
	else if(flag[MID_LINE] == LINE_IS_BLUE){
		chprintf((BaseSequentialStream *) &SD3, "RUSSIA\n");
		return;
	}
	else if((flag[TOP_LINE] == LINE_IS_GREEN)){
		chprintf((BaseSequentialStream *) &SD3, "IRAN\n");
		return;
	}
	else if(flag[TOP_LINE] == LINE_IS_RED){
		chprintf((BaseSequentialStream *) &SD3, "CHINA\n");
		return;
	}
	else{
		chprintf((BaseSequentialStream *) &SD3, "idk\n");
		return;
	}
}

void announce_flag_v2(void){

	/*
	if (flag[0]> ENOUGH_RED)
	{
		//set_current_country(0); //china
		chprintf((BaseSequentialStream *) &SD3, "CHINA\n");
	}
	
	if (flag[1]> ENOUGH_GREEN){
		//set_current_country(1); //IRAN
		chprintf((BaseSequentialStream *) &SD3, "IRAN\n");
	}
	
	if (flag[2]> ENOUGH_BLUE){
		//set_current_country(2); //RUSSIA
		chprintf((BaseSequentialStream *) &SD3, "RUSSIA\n");
	}
	*/

	for (uint8_t i = 0; i < 3; i++)
	{
		if(flag[i]> ENOUGH_COLOR_REPETITION){
			chprintf((BaseSequentialStream *) &SD3, "i %d\n", i);
			set_current_country(i);
			set_current_state(ANIMATION);
			erease_flag();
		}
	}
	
}

void init_consistency(void){
	for(uint8_t i=0 ; i<CONSISTENT_ENOUGH ; i++){
		consistency[i] = I_DONT_KNOW; // defined as 8, which corresponds to an uncertainty 
	}
}

void actualise_consistency(uint8_t result){ //result = [0,1,2,7,8]
	consistency[index_consistency] = result;
	index_consistency++;
	if(index_consistency>=(CONSISTENT_ENOUGH)){
		index_consistency = 0;
	}
}

bool verify_consistency(void){
	for(uint8_t i=1 ; i<CONSISTENT_ENOUGH ; i++){	// checks an index i and the one before
		if(consistency[i]!=consistency[i-1]){
			return FALSE;
		}
	}
	return TRUE;
}

uint16_t extract_line_width(uint8_t *buffer){ 	// "buffer" = once the intensities have been sorted out 
												// = "image"  ≠ buffer coming directly from camera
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
		//set_still_searching_line(true);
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

		if((10*VL53L0X_get_dist_mm()) < GOAL_DISTANCE){
			//set_still_searching_line(false);
		}
		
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
	po8030_advanced_config(FORMAT_RGB565, 0, selected_line_value, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
	dcmi_prepare();

    while(1){
		//Takes pixels 0 to IMAGE_BUFFER_SIZE of the lines USED_LINE and USED_LINE + 1 (minimum 2 lines because reasons)
		po8030_advanced_config(FORMAT_RGB565, 0, selected_line_value, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
        //starts a capture
		dcmi_capture_start();
		//waits for the capture to be done
		wait_image_ready();
		//signals an image has been captured
		if(get_current_state()==IDENTIFY_FLAG){ 
			chBSemSignal(&image_ready_sem);
		}
    }
}

static THD_WORKING_AREA(waProcessImage, 1024);
static THD_FUNCTION(ProcessImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	uint8_t *img_buff_ptr;
	uint8_t imageR[IMAGE_BUFFER_SIZE] = {0};
	uint8_t imageG[IMAGE_BUFFER_SIZE] = {0};
	uint8_t imageB[IMAGE_BUFFER_SIZE] = {0};
	uint16_t lineWidth = 0;
	//bool send_to_computer = true;

    while(1){
		for(uint8_t j = 0; j<MEAN_BUFFERS; j++){// loop for an average on "MEAN_BUFFERS" buffers

			//waits until an image has been captured
			chBSemWait(&image_ready_sem);
			//gets the pointer to the array filled with the last image in RGB565    
			img_buff_ptr = dcmi_get_last_image_ptr();

			for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
				// RED: [RRRRR000]
				intensities[0]= imageR[i/2] = (uint8_t)img_buff_ptr[i] & 0xF8;
				
				// GREEN: [GGGGGG00]
				intensities[1] = imageG[i/2] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5 ) + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
				
				// BLUE: [BBBBB00]
				intensities[2] = imageB[i/2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;

				add_for_average();
				// Worst case for mean_intensities[green]:
				// = [111111000]*(IMAGE_BUFFER_SIZE/2)*MEAN_BUFFER 
				// > 80'000*MEAN_BUFFER <=> mean_intensities contains uint32_t										  

			}
			
			lineWidth = extract_line_width(imageR);

			//converts the width into a distance between the robot and the camera
			if(lineWidth){
				distance_cm = PXTOCM/lineWidth;
			}
		
			/*
			if(send_to_computer){
				//sends to the computer the image
				//SendUint8ToComputer(image, IMAGE_BUFFER_SIZE);
			}
			//invert the boo
			send_to_computer = !send_to_computer;
			*/
		}
		//divise_pour_moyenner();
		actualise_consistency(max3(mean_intensities));

		if(verify_consistency()){
			chprintf((BaseSequentialStream *) &SD3, "selected_line_value: %d \n", get_selected_line_value());
			announce_consistent_result(max3(mean_intensities));
			flag[max3(mean_intensities)]++;

			/*if(detection_envoyable){
				announce_flag();
				detection_envoyable = (!detection_envoyable);
			}*/
			announce_flag_v2();
			incr_selected_line();
		}
		
		nettoyage_de_printemps(); //remet à 0 les scores, intensities etc...
		chThdSleepMilliseconds(500);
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

/*
void select_color_detection(color_detection_t choice_detect_color){
	// Set off the RGB LED
	set_rgb_led(USED_RGB_LED, 0, 0, 0);
	detect_color = choice_detect_color;
}
*/

void incr_selected_line(void){
	
	if( selected_line_value > 360){
		selected_line_value = 20;
	}
	else{
		selected_line_value += 10;
	}
}

uint16_t get_selected_line_value(void){
	return selected_line_value;
}

void toogle_selected_line(void){
	if(selected_line == TOP_LINE){
		selected_line = MID_LINE;
		selected_line_value = MID_LINE_VALUE;
		detection_envoyable = FALSE;
		//chprintf((BaseSequentialStream *) &SD3, "toogled top->bottom \n");
	}
	else{
		selected_line = TOP_LINE;
		selected_line_value = TOP_LINE_VALUE;
		detection_envoyable = TRUE;
		//chprintf((BaseSequentialStream *) &SD3, "toogled bottom->top \n");
	}
}

void erease_flag(void){
	for (size_t i = 0; i < 3; i++)
	{
		flag[i]=0;
	}
}