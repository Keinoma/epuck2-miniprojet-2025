#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <sensors/VL53L0X/VL53L0X.h>
#include <leds.h>
#include <leds.h>

#include "process_image.h"
#include "animation.h"
#include "movement.h"
#include "main.h"
#include "fsm.h"


static BSEMAPHORE_DECL(image_ready_sem, TRUE);

static line_selection_t selected_line = TOP_LINE;
static uint16_t selected_line_value = TOP_LINE_VALUE;
static bool detection_envoyable = FALSE;

static uint16_t intensities[NB_COLOURS_DETECTABLE] = {0};
static uint32_t mean_intensities[NB_COLOURS_DETECTABLE] = {0}; 
	// uint32_t is enough, ctrl+F in process_image.c "MEAN_BUFFERmax"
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

	bool is_valid = FALSE;
	for (uint8_t i = 0; i < NB_COLOURS_DETECTABLE; i++)
	{
		is_valid = (((i<TOO_SMALL) && (flag[i] >= ENOUGH_COLOR_REPETITION)) || ((i>LINE_IS_BLUE) && (flag[i] >= TOO_MANY_ATTEMPTS))); 

		if(is_valid){
			chprintf((BaseSequentialStream *) &SD3, "i %d\n", i);

			set_current_country(i);
			empty_flag();
			set_current_state(ANIMATION);
		}
	}
}

void empty_flag(void){
	for(uint8_t i=0 ; i<NB_COLOURS_DETECTABLE ; i++){
		flag[i] = 0;
	}
}

void init_consistency(void){

	for(uint8_t i = 0 ; i<CONSISTENT_ENOUGH ; i++){
		consistency[i] = NB_COLOURS_DETECTABLE;
		// Here is the only place where consistency can containing results = 5
		// So the last consistent result won't impact the first intermediate_result of the next detection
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

static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
	po8030_advanced_config(FORMAT_RGB565, 0, selected_line_value, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
	dcmi_prepare();

    while(1){

		chBSemWait(&identifyflag);

			//Takes pixels 0 to IMAGE_BUFFER_SIZE of the lines USED_LINE and USED_LINE + 1 (minimum 2 lines because reasons)
			po8030_advanced_config(FORMAT_RGB565, 0, selected_line_value, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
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
	uint8_t intermediate_result = 0;



    while(1){
		for(uint8_t j = 0; j<MEAN_BUFFERS; j++){// loop for an average on "MEAN_BUFFERS" buffers

			//waits until an image has been captured
			chBSemWait(&image_ready_sem);
			//gets the pointer to the array filled with the last image in RGB565    
			img_buff_ptr = dcmi_get_last_image_ptr();

			for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
				
				intensities[0] = (uint8_t)img_buff_ptr[i] & 0xF8;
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

		}}

		// At this point, only the three first index of mean_intensities are fullfilled
		intermediate_result = max3(mean_intensities);
		// Now, intermediate_result can = (0,1,2,3,4)
		// 0:red, 1:green, 2:blue, 3:small, 4:idk

		actualise_consistency(intermediate_result);

		if(verify_consistency()){ 
		//the intermediate_result is detetcted enough times consecutively to be considered as consistent

			chprintf((BaseSequentialStream *) &SD3, "selected_line_value: %d \n", get_selected_line_value());
			announce_consistent_result(intermediate_result);
			flag[intermediate_result]++;

			announce_flag();
			incr_selected_line();

		}
		nettoyage_de_printemps();

		chBSemSignal(&verifystate);
		chThdYield(); 
    }
}

void process_image_start(void){
	chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
	chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}

void incr_selected_line(void){
// To avoid iterating through the whole flag
// We select lines around the three main lines of each known flag
	
	if( selected_line_value >= BOTTOM_LINE_VALUE){
		selected_line_value = TOP_LINE_VALUE;
		empty_flag();
	}
	else if(selected_line_value == (TOP_LINE_VALUE + ENOUGH_TOP_LINES)){
		selected_line_value = MID_LINE_VALUE;
		empty_flag();
	}
	else{
		selected_line_value += INCREMENT_LINE;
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
