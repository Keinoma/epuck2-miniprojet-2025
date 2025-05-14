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

static uint8_t selected_line_pos = TOP_LINE;
static uint16_t selected_line_val = TOP_LINE_VAL;

static uint16_t intensities[NB_COLOURS_DETECTABLE] = {0};
static uint32_t mean_intensities[NB_COLOURS_DETECTABLE] = {0}; 
	// uint32_t is enough, ctrl+F in process_image.c "MEAN_BUFFERmax"
static uint8_t consistency[CONSISTENT_ENOUGH];
static uint8_t index_consistency = 0;
static uint16_t flag[SIZE_FLAG] = {0}; 	// 0:TOP_LINE, 1:MID_LINE, 2:BOTTOM_LINE, 3:FLAG_VALID
static uint8_t flag_vtest_opti = 63; 	// 0b00111111 (= idk for each line pos)
										// b7b6: validation, b5b4:BOTTOM_LINE, b3b2:MID_LINE, b1b0: TOP_LINE
										// At each posistion, the color is encoded in two bits
static uint8_t last_valid_flag = 63;	// 0b00111111 (= idk for each line pos)





//==================================================================== MODIFYING ARRAYS
uint8_t max32(uint32_t* tab){
	//retourne l'indice d'un array dont la valeur est la plus élevée
	//si non-applicable, retourne TOO_SMALL ou I_DONT_KNOW
	
	if((tab[0]-THRESHOLD_DIFF)>tab[1] && (tab[0]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_RED;							// it's red
	}
	else if ((tab[1]-THRESHOLD_DIFF)>tab[0] && (tab[1]-THRESHOLD_DIFF)>tab[2])
	{
		return LINE_IS_GREEN;						// it's green
	}
	else if ((tab[2]-THRESHOLD_DIFF)>tab[0] && (tab[2]-THRESHOLD_DIFF)>tab[1]) 
	{
		return LINE_IS_BLUE;						// it's blue
	}
	/*
	pdt test nvelle identification flag
	
	else if(tab[0]<THRESHOLD_DIFF && tab[1]<THRESHOLD_DIFF && tab[2]<THRESHOLD_DIFF){
		return TOO_SMALL;		// intensities too small
	}
	*/
	else{
		return I_DONT_KNOW;		// we have an equality(white, black or grey) or an error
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





//==================================================================== MODIFYING FLAG
void empty_flag(void){
	for(uint8_t i=0 ; i<=BOTTOM_LINE ; i++){
		//flag[i] = 0; pdt test nvelle identification flag
		flag[i] = I_DONT_KNOW;
	}
	flag[FLAG_VALIDATION] = 0;
}

void empty_flag_opti(void){
	flag_vtest_opti = 63;  							// 0b00111111 -> not valid + "idk" for each line_pos
}

void incr_validation(void){
	
	if(flag_vtest_opti < 128){						// if b7b6 <= 1 (else, flag is valid)

		flag_vtest_opti += 64;						// adds 0b01000000
	}
	else{
		last_valid_flag = flag_vtest_opti;
		flag_vtest_opti = (flag_vtest_opti & 63);	// resets b6 = b7 = 0
	}
}

uint8_t write_on_uint8(uint8_t canevas, uint8_t pos, uint8_t val){
// This function could be directly in build_flag(), 
// but separating them allows us to change easily the flag format (to uint16_t for ex)

	if(val >= I_DONT_KNOW){							// I_DONT_KNOW = 3
		val = I_DONT_KNOW;							// keep it only on 2bits
	}

	uint8_t mask = (3 <<(2*pos)); 					// exemple with pos=2: mask1=0b00110000
	mask = ~mask;									
	canevas = (canevas & mask);						// 00 where the val will be written

	mask = (val << (2*pos));						// mask2=0b00**0000
	canevas = (canevas | mask);						// resultwhere the 00 were written

	return canevas;
}

void build_flag_opti(uint8_t line_pos, uint8_t result){
// At this point result is considered as consistent

	flag_vtest_opti = write_on_uint8(flag_vtest_opti, line_pos, result);

	/*
	if(line_pos == BOTTOM_LINE){

		last_valid_flag = flag_vtest_opti;
		//announce_flag_opti();
		chSysLock();
		set_current_state(LINK_FLAG2ANIMATION);
		chSysUnlock();
	}
	*/
}


//==================================================================== MODIFYING CONSISTENCY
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






//==================================================================== ANNOUNCEMENTS
void announce_consistent_result(uint8_t consistent_result){

	chprintf((BaseSequentialStream *) &SD3, "\n\nselected_line_val: %d \n", get_selected_line_val());

	switch(consistent_result){
		case LINE_IS_RED:
			chprintf((BaseSequentialStream *) &SD3, "-----donc RED----- \n");
			set_rgb_led(LED2, 255, 0, 0);
			break;
		case LINE_IS_GREEN:
			chprintf((BaseSequentialStream *) &SD3, "-----donc GREEN----- \n");
			set_rgb_led(LED2, 0, 255, 0);
			break;
		case LINE_IS_BLUE:
			chprintf((BaseSequentialStream *) &SD3, "-----donc BLUE----- \n");
			set_rgb_led(LED2, 0, 0, 255);
			break;
		case TOO_SMALL:
			chprintf((BaseSequentialStream *) &SD3, "-----intensités trop faibles-----\n");
			set_rgb_led(LED2, 20, 20, 20);
			break;
		case I_DONT_KNOW:
			chprintf((BaseSequentialStream *) &SD3, "-----donc jsp----- \n");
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

void announce_flag_vtest(void){
	
	if(flag[FLAG_VALIDATION] >= 2){

		chprintf((BaseSequentialStream *) &SD3, "======== flag: %d, %d, %d", flag[TOP_LINE], flag[MID_LINE], flag[BOTTOM_LINE]);
		flag[FLAG_VALIDATION] = 0;
	}
}

void announce_flag_opti(void){
// (128 = 0b10000000), b7b6 are the counter that defines wether the flag is valid or not
// When b7b6>=2, the flag is valid

	chprintf((BaseSequentialStream *) &SD3, "\n======== flag:");

	uint8_t temp = get_color_TOP(flag_vtest_opti);
	chprintf((BaseSequentialStream *) &SD3, "TOP: %d", temp);

	temp = get_color_MID(flag_vtest_opti);
	chprintf((BaseSequentialStream *) &SD3, "MID: %d", temp);

	temp = get_color_BOTTOM(flag_vtest_opti);
	chprintf((BaseSequentialStream *) &SD3, "BOTTOM: %d", temp);

	flag_vtest_opti = (flag_vtest_opti & 63);	// reset the validation
												// 63 = 0b00111111				
}



//=================================================== GETTERS FOR DIFF PARTS OF THE FLAG
uint8_t get_color_TOP(uint8_t any_flag){

	uint8_t temp = any_flag;
	temp = (temp & 3);				// 3=0b00000011
	
	return temp;
}

uint8_t get_color_MID(uint8_t any_flag){

	uint8_t temp = any_flag;
	temp = (temp & 12);				// 12=0b00001100
	temp = (temp>> 2*MID_LINE);
	
	return temp;
}

uint8_t get_color_BOTTOM(uint8_t any_flag){

	uint8_t temp = any_flag;
	temp = (temp & 48);				// 48=0b00110000
	temp = (temp>> 2*BOTTOM_LINE);
	
	return temp;
}

uint8_t get_VALIDATION(uint8_t any_flag){

	uint8_t temp = any_flag;
	temp = (temp & 192);			// 192=0b11000000
	temp = (temp>> 2*FLAG_VALIDATION);
	
	return temp;
}

uint8_t get_last_valid_flag(void){

	return last_valid_flag;
}




//==================================================================== MODIFYING SELECTED LINE
void incr_selected_line_val(void){
	
	selected_line_val += INCREMENT_LINE;

	switch(selected_line_pos){
		case TOP_LINE:
			if(selected_line_val >= TOP_LINE_LIMIT){ 
				selected_line_val = TOP_LINE_VAL;
			}
			break;
		
		case MID_LINE:
			if(selected_line_val >= MID_LINE_LIMIT){
				selected_line_val = MID_LINE_VAL;
			}
			break;
		
		case BOTTOM_LINE:
			if(selected_line_val >= BOTTOM_LINE_LIMIT){
				selected_line_val = BOTTOM_LINE_VAL;
			}
			break;
	}
}

void incr_selected_line_pos(void){

	switch(selected_line_pos){
		case TOP_LINE:
			selected_line_pos = MID_LINE;
			selected_line_val = MID_LINE_VAL;
			chprintf((BaseSequentialStream *) &SD3, "\n\n TOP->MID \n\n");
			break;
		
		case MID_LINE:
			selected_line_pos = BOTTOM_LINE;
			selected_line_val = BOTTOM_LINE_VAL;
			chprintf((BaseSequentialStream *) &SD3, "\n\n MID->BOTTOM \n\n");
			break;
		
		case BOTTOM_LINE:
			selected_line_pos = TOP_LINE;
			selected_line_val = TOP_LINE_VAL;
			chprintf((BaseSequentialStream *) &SD3, "\n\n BOTTOM->TOP \n");
			break;
	}
}

void reset_line_val(void){
	selected_line_pos = TOP_LINE;
	selected_line_val = TOP_LINE_VAL;
}

uint16_t get_selected_line_val(void){
	return selected_line_val;
}


//==================================================================== THREADS
static THD_WORKING_AREA(waCaptureImage, 256);
static THD_FUNCTION(CaptureImage, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
	po8030_advanced_config(FORMAT_RGB565, 0, selected_line_val, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
	dcmi_enable_double_buffering();
	dcmi_set_capture_mode(CAPTURE_ONE_SHOT);
	dcmi_prepare();

    while(1){

		chBSemWait(&identifyflag);

			po8030_advanced_config(FORMAT_RGB565, 0, selected_line_val, IMAGE_BUFFER_SIZE, 2, SUBSAMPLING_X1, SUBSAMPLING_X1);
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
		chBSemWait(&image_ready_sem);  

			img_buff_ptr = dcmi_get_last_image_ptr();

			for(uint16_t i = 0 ; i < (2 * IMAGE_BUFFER_SIZE) ; i+=2){
				
				intensities[0] = (uint8_t)img_buff_ptr[i] & 0xF8;
				intensities[1] = (((uint8_t)img_buff_ptr[i] & 0x07) << 5 ) + (((uint8_t)img_buff_ptr[i+1] & 0xE0) >> 3);
				intensities[2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;
			//	intensities[2] = imageB[i/2] = ((uint8_t)img_buff_ptr[i+1] & 0x1F) << 3;

				add_for_average(); 
				// 1)	no need to divide: won't save memory & final comparison seeks a maximum either way
				// 2)	Worst case for mean_intensities[green]:
				// 		= [111111000]*(IMAGE_BUFFER_SIZE/2)*MEAN_BUFFER 
				// 		> 80'000*MEAN_BUFFER <=> mean_intensities must contain uint32_t										  

		}}

		// At this point, only the three first index of mean_intensities are fullfilled
		intermediate_result = max32(mean_intensities);
		// Now, intermediate_result can = (0,1,2,3,4)
		// 0:red, 1:green, 2:blue, 3:small, 4:idk

		actualise_consistency(intermediate_result);

		if(verify_consistency()){ 
		//the intermediate_result was detetcted enough times consecutively, it's now considered as consistent

			announce_consistent_result(intermediate_result); 
			//flag[intermediate_result]++;
			//flag[selected_line_pos] = intermediate_result;
			build_flag_opti(selected_line_pos, intermediate_result);

			// just pr debug l'opti
			switch(selected_line_pos){	
				case TOP_LINE:
					chprintf((BaseSequentialStream *) &SD3, " donc top: %d\n", get_color_TOP(flag_vtest_opti));
					break;
				case MID_LINE:
					chprintf((BaseSequentialStream *) &SD3, " donc mid: %d\n", get_color_MID(flag_vtest_opti));
					break;
				case BOTTOM_LINE:
					chprintf((BaseSequentialStream *) &SD3, " donc bottom: %d\n", get_color_BOTTOM(flag_vtest_opti));
					break;
			}

			chprintf((BaseSequentialStream *) &SD3, " flag opti: %d\n", flag_vtest_opti);
			chprintf((BaseSequentialStream *) &SD3, " flag valid: %d\n", last_valid_flag);

			if(selected_line_pos == BOTTOM_LINE){
				last_valid_flag = flag_vtest_opti;
				chprintf((BaseSequentialStream *) &SD3, " flag opti: %d\n", flag_vtest_opti);
				chprintf((BaseSequentialStream *) &SD3, " flag valid: %d\n", last_valid_flag);
				//announce_flag_opti();
				chSysLock();
				set_current_state(LINK_FLAG2ANIMATION);
				chSysUnlock();
			}
			else{	
				incr_selected_line_pos();
				init_consistency();
			}
		}
		
		incr_selected_line_val();
		nettoyage_de_printemps();
		// Here, we don't want to init_consistency because the result isn't consistent yet

		chBSemSignal(&verifystate);
		chThdYield();
    }
}

void process_image_start(void){
	chThdCreateStatic(waProcessImage, sizeof(waProcessImage), NORMALPRIO, ProcessImage, NULL);
	chThdCreateStatic(waCaptureImage, sizeof(waCaptureImage), NORMALPRIO, CaptureImage, NULL);
}



