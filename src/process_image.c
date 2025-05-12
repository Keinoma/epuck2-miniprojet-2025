#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <sensors/VL53L0X/VL53L0X.h>
#include <leds.h>
#include <leds.h>

#include "process_image.h"
#include "movement.h"
#include "main.h"
#include "fsm.h"


static BSEMAPHORE_DECL(image_ready_sem, TRUE);

static float distance_cm = 0;
static uint16_t line_position = IMAGE_BUFFER_SIZE/2;	//middle
static line_selection_t selected_line = TOP_LINE;
static uint16_t selected_line_value = TOP_LINE_VALUE;
static bool detection_envoyable = FALSE;

static uint16_t intensities[NB_COLOURS_DETECTABLE] = {0};
static uint32_t mean_intensities[NB_COLOURS_DETECTABLE] = {0}; 
	// uint32_t is enough, ctrl+F in process_image.c "MEAN_BUFFERmax"
static uint8_t intermediate_result = 0;
static uint8_t consistency[CONSISTENT_ENOUGH];
static uint8_t index_consistency = 0;
static uint16_t flag[NB_COLOURS_DETECTABLE] = {0}; //0:red, 1:green, 2:blue, 3:small, 4:idk


uint8_t max3(uint32_t* tab){
	//retourne l'indice d'un array dont la valeur est la plus élevée
	//si non-applicable, retourne TOO_SMALL ou I_DONT_KNOW
	
	if((tab[0]-THRESHOLD_DIFF)>tab[1] && (tab[0]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_RED;		// it's red
	}
	else if ((tab[1]-THRESHOLD_DIFF)>tab[0] && (tab[1]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_GREEN;	// it's green
	}
	else if ((tab[2]-THRESHOLD_DIFF)>tab[0] && (tab[2]-THRESHOLD_DIFF)>tab[1]) 
	{
		return LINE_IS_BLUE;	// it's blue
	}
	else if(tab[0]<THRESHOLD_DIFF && tab[1]<THRESHOLD_DIFF && tab[2]<THRESHOLD_DIFF){
		return TOO_SMALL;		// intensities too small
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
	intermediate_result = 0;
}

void add_for_average(void){
	for(uint8_t i = 0 ; i < NB_COLOURS_DETECTABLE ; i++){
		mean_intensities[i] += intensities[i];
	}
}

void announce_consistent_result(uint8_t consistent_result){

	switch(consistent_result){
		case LINE_IS_RED:
			chprintf((BaseSequentialStream *) &SD3, "-----donc RED----- \n\n\n");
			set_rgb_led(LED2, 255, 0, 0);
			break;
		case LINE_IS_GREEN:
			chprintf((BaseSequentialStream *) &SD3, "-----donc GREEN----- \n\n\n");
			set_rgb_led(LED2, 0, 255, 0);
			break;
		case LINE_IS_BLUE:
			chprintf((BaseSequentialStream *) &SD3, "-----donc BLUE----- \n\n\n");
			set_rgb_led(LED2, 0, 0, 255);
			break;
		case TOO_SMALL:
			chprintf((BaseSequentialStream *) &SD3, "-----intensités trop faibles-----  \n\n");
			set_rgb_led(LED2, 20, 20, 20);
			break;
		case I_DONT_KNOW:
			chprintf((BaseSequentialStream *) &SD3, "-----donc jsp-----  \n\n");
			set_rgb_led(LED2, 255, 255, 255);
			break;
	}
}

void announce_flag_v1(void){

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

void announce_flag(void){
// In our case, not many flags. One flag/colour
// This function would grow significantly if we had more flag to detect

	for (uint8_t i = 0; i < NB_COLOURS_DETECTABLE; i++)
	{
		if(flag[i] >= ENOUGH_COLOR_REPETITION){
			chprintf((BaseSequentialStream *) &SD3, "i %d\n", i);

			set_current_country(i);
			erease_flag();
			set_current_state(ANIMATION);
			/*
			CameraSuspended = TRUE;
			chThdSuspendS(&refCamera);	//suspend only if a country is detected
			*/
		}
	}
}


void init_consistency(void){

	for(uint8_t i = 0 ; i<CONSISTENT_ENOUGH ; i++){
		consistency[i] = NB_COLOURS_DETECTABLE;
		// Here is the only place where consistency can have a result of 5
		// So the last consistent decision won't impact the first intermediate_result for the next detection
	}
}

void actualise_consistency(uint8_t result){ 
//	result = 0:red, 1:green, 2:blue, 3:small, 4:idk

	consistency[index_consistency] = result;
	index_consistency++;
	if(index_consistency>=(CONSISTENT_ENOUGH)){
		index_consistency = 0;
	}
}

bool verify_consistency(void){
//	check if many times the same result, to avoid abrupt decision changes
// 	each value must be = to the previous one

	for(uint8_t i=1 ; i<CONSISTENT_ENOUGH ; i++){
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
	/*
	uint8_t imageG[IMAGE_BUFFER_SIZE] = {0};
	uint8_t imageB[IMAGE_BUFFER_SIZE] = {0};
	*/
	uint16_t lineWidth = 0;
	//thread_reference_t refCamera;

    while(1){
		for(uint8_t j = 0; j<MEAN_BUFFERS; j++){// loop for an average on "MEAN_BUFFERS" buffers

			//waits until an image has been captured
			chBSemWait(&image_ready_sem);
			//gets the pointer to the array filled with the last image in RGB565    
			img_buff_ptr = dcmi_get_last_image_ptr();

			for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
				
				intensities[0] = imageR[i/2] = (uint8_t)img_buff_ptr[i] & 0xF8;
				// RED: [RRRRR000]
				
				intensities[1] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5 ) + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
				// GREEN: [GGGGGG00]
				
				intensities[2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
				//intensities[2] = imageB[i/2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
				// BLUE: [BBBBB00]

				add_for_average(); 
				// 1)	no need to divide: won't save memory & final comparison seeks a maximum either way
				// 2)	Worst case for mean_intensities[green]:
				// 		= [111111000]*(IMAGE_BUFFER_SIZE/2)*MEAN_BUFFER 
				// 		> 80'000*MEAN_BUFFER <=> mean_intensities must contain uint32_t										  

			}
			
			lineWidth = extract_line_width(imageR);
			if(lineWidth){
			//converts the width into a distance between the robot and the camera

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

		// At this point, only the three first index of mean_intensities are fullfilled
		intermediate_result = max3(mean_intensities);
			// Now, intermediate_result can = (0,1,2,3,4)
			// 0:red, 1:green, 2:blue, 3:small, 4:idk

		actualise_consistency(intermediate_result);

		if(verify_consistency()){ 
		//the intermediate_result is detetcted enough times consecutively to be considered consistent

			chprintf((BaseSequentialStream *) &SD3, "selected_line_value: %d \n", get_selected_line_value());
			announce_consistent_result(intermediate_result);
			flag[intermediate_result]++;

			announce_flag();
			incr_selected_line();
			chThdSleepMilliseconds(500);

		}
		nettoyage_de_printemps(); //remet à 0 les scores, intensities etc...
		chThdYield(); 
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

void reset_line_value(void){
	selected_line_value = TOP_LINE_VALUE;
}

void erease_flag(void){
	for (size_t i = 0; i < NB_COLOURS_DETECTABLE; i++)
	{
		flag[i]=0;
	}
}

bool CameraIsSuspended(void){
	return CameraSuspended;
}
 
void toogle_CamSusp(void){
	CameraSuspended = !(CameraSuspended);
}