#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <sensors/VL53L0X/VL53L0X.h>


#include "movement.h"
#include "main.h"
#include "process_image.h"
#include "fsm.h"
#include "animation.h"


static bool enabled_motors = false;

static systime_t time_a = 0;
static systime_t time_b = 0;

void rotate_ccw(void){
	right_motor_set_speed(SPEED_TURN);
	left_motor_set_speed(-SPEED_TURN);
	//chprintf((BaseSequentialStream *) &SD3, "\n\n rotating ccw  \n\n");
}

void rotate_cw(void){
	right_motor_set_speed(-SPEED_TURN);
	left_motor_set_speed(SPEED_TURN);
	//chprintf((BaseSequentialStream *) &SD3, "\n\n rotating cw  \n\n");
}

void go_forward(void){
	right_motor_set_speed(SPEED_STRAIGHT);
	left_motor_set_speed(SPEED_STRAIGHT);
}

void go_backward(void){
	right_motor_set_speed(-SPEED_STRAIGHT);
	left_motor_set_speed(-SPEED_STRAIGHT);
}

void halt_motors(void){
	right_motor_set_speed(0);
	left_motor_set_speed(0);
	chprintf((BaseSequentialStream *) &SD3, "\n\n halting  \n\n");
}


//=====================================================================================
static THD_WORKING_AREA(waSearchFlag, 256);
static THD_FUNCTION(SearchFlag, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
	


	uint16_t distance_flag = 0;


    while(1){	
		chBSemWait(&searchflag);
			
			chprintf((BaseSequentialStream *) &SD3, "\n\n turn  \n\n");
			rotate_ccw();

			distance_flag = VL53L0X_get_dist_mm();
			chprintf((BaseSequentialStream *) &SD3, "distance: %d mm\n", distance_flag);

			if(distance_flag < SEARCH_DIST_MIN)
			{
				chprintf((BaseSequentialStream *) &SD3, "\n\n stop search  \n\n");
				begin_time_measure();
				
				chSysLock();
				set_current_state(FINISH_ROTATION);
				chSysUnlock(); 

				chBSemSignal(&verifystate);
				chThdSleepMilliseconds(200);
			}		
		
		chBSemSignal(&verifystate);
		// when a thread is done with is task and sets the current_state
		// it will automatically call the Manager's thread
		chThdYield();
    }
}

void SearchFlag_start(void) {
	chThdCreateStatic(waSearchFlag, sizeof(waSearchFlag), NORMALPRIO, SearchFlag, NULL);
}


//=====================================================================================
static THD_WORKING_AREA(waFinishRota, 256);
static THD_FUNCTION(FinishRota, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	
    while(1){

		chBSemWait(&finishrota);

			rotate_ccw();
			time_b = chVTGetSystemTime();

			if(time_b > (time_a + MS2ST(TIME_FINISH_ROTA))){

				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				
				chSysLock();
				set_current_state(IDENTIFY_FLAG);
				chSysUnlock(); 

				chBSemSignal(&verifystate);
				chThdSleepMilliseconds(200);
			}

		chBSemSignal(&verifystate);
		chThdYield();
    }
}

void FinishRota_start(void) {
	chThdCreateStatic(waFinishRota, sizeof(waFinishRota), NORMALPRIO, FinishRota, NULL);
}


//=====================================================================================
static THD_WORKING_AREA(waPrepareNext, 256);
static THD_FUNCTION(PrepareNext, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while(1){

		chBSemWait(&preparenext);

			rotate_ccw();
			init_consistency();
			empty_flag();
			reset_line_value();
        	// So the last consistent decision won't impact the first intermediate_result for the next detection
			
			time_b = chVTGetSystemTime();

			if(time_b > (time_a + MS2ST(TIME_PREPARE_NEW))){

				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				
				chSysLock();
				set_current_state(SEARCH_FLAG);
				chSysUnlock(); 
				

				chBSemSignal(&verifystate);
				chThdSleepMilliseconds(200);
			}
			
		chBSemSignal(&verifystate);
		chThdYield();		
    }
}

void PrepareNext_start(void) {
	chThdCreateStatic(waPrepareNext, sizeof(waPrepareNext), NORMALPRIO, PrepareNext, NULL);
}



void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}

void toogle_enabled_motors() {
	enabled_motors = !enabled_motors;
}



void begin_time_measure(void){
	time_a = chVTGetSystemTime();
}
