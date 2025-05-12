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

static BSEMAPHORE_DECL(approach_flag, TRUE);
static bool enabled_motors = false;

static systime_t time_a = 0;
static systime_t time_b = 0;

static uint8_t dist_a = 0;
static uint8_t dist_b = 0;
static uint8_t dist_updated = 0;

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



int16_t pi_regulator(uint8_t distance, uint8_t goal){

	float error = 0;
	float speed = 0;
	static float sum_error = 0;
	error = distance - goal;

	//disables the PI regulator if the error is to small
	//this avoids to always move as we cannot exactly be where we want and 
	//the camera is a bit noisy
	if(fabs(error) < ERROR_THRESHOLD){
		return 0;
	}

	sum_error += error;

	//we set a maximum and a minimum for the sum to avoid an uncontrolled growth
	//anti-windup measures litterally
	if(sum_error > MAX_SUM_ERROR){
		sum_error = MAX_SUM_ERROR;
	}else if(sum_error < -MAX_SUM_ERROR){
		sum_error = -MAX_SUM_ERROR;
	}

	speed = KP * error + KI * sum_error;

    return (int16_t)speed;
}

static THD_WORKING_AREA(waPrepNextDetect, 256);
static THD_FUNCTION(PrepNextDetect, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	
    //int16_t speed = 0;
    int16_t speed_correction = 0;
	uint16_t distance_flag = 0;
    systime_t time = chVTGetSystemTime();

    while(1){

		if(get_current_state()==SEARCH_FLAG){
			
			chprintf((BaseSequentialStream *) &SD3, "\n\n turn  \n\n");
			rotate_ccw();

			distance_flag = VL53L0X_get_dist_mm();
			chprintf((BaseSequentialStream *) &SD3, "distance: %d mm\n", distance_flag);

			if(distance_flag < SEARCH_DIST_MIN)
			{
				chprintf((BaseSequentialStream *) &SD3, "\n\n stop search  \n\n");
				set_current_state(FINNISH_ROTATION);
				begin_time_measure();
			}		
		} 

		if(get_current_state()==FINNISH_ROTATION){

			rotate_ccw();
			time_b = chVTGetSystemTime();

			if(time_b > (time_a + MS2ST(DELTA_TIME_ROTA))){

				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				//set_current_country(CAT);
				set_current_state(IDENTIFY_FLAG); 
				chThdSleepMilliseconds(1000);
			}
		}

		if(get_current_state()==PREPARE_NEXT_DETECTION){
			rotate_ccw();
			time_b = chVTGetSystemTime();

			if(time_b > (time_a + MS2ST(DELTA_TIME_ROTA*4))){

				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				//set_current_country(CAT);
				reset_line_value();
				set_current_state(SEARCH_FLAG); 
			}	
		}

		if(get_current_state()==CENTER_FLAG){ // no forward or backward
			chprintf((BaseSequentialStream *) &SD3, "\n\n centering  \n\n");
			time = chVTGetSystemTime();
			speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2)); 
			
			if(abs(speed_correction) < ROTATION_THRESHOLD){
				speed_correction = 0;
				set_current_state(IDENTIFY_FLAG);
			}
			if (enabled_motors){
				right_motor_set_speed(ROTATION_COEFF * speed_correction);
				left_motor_set_speed(ROTATION_COEFF * speed_correction);
			}
			chThdSleepUntilWindowed(time, time + MS2ST(10)); //100Hz
			// [ms]->[system ticks]
		}

		if(get_current_state()==APPROACH_FLAG){ // forward
			go_forward();
			if(VL53L0X_get_dist_mm()<APPROACH_DIST)
				{
					chprintf((BaseSequentialStream *) &SD3, "\n\n stop motors  \n\n");
					halt_motors();
					set_current_state(ANIMATION); 
				}
		}
		chThdYield();
    }
}

void PrepNextDetect_start(void) {
	chThdCreateStatic(waPrepNextDetect, sizeof(waPrepNextDetect), NORMALPRIO, PrepNextDetect, NULL);
}


static THD_WORKING_AREA(waSearchFlag, 256);
static THD_FUNCTION(SearchFlag, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	while(1){

		if(get_current_state()==SEARCH_FLAG){

			rotate_ccw();
			dist_b = VL53L0X_get_dist_mm();
			//dist_a = VL53L0X_get_dist_mm();
			chprintf((BaseSequentialStream *) &SD3, "As: %d \n", dist_a);
			chprintf((BaseSequentialStream *) &SD3, "Bs: %d \n", dist_b);
			
			if((dist_a != 0) && ((dist_a - dist_b) > BIG_DIST_GAP)){
				set_current_state(CENTER_FLAG); 
			}
			else{
				dist_a = dist_b;
			}
		}
		/*
		while(get_current_state()==SEARCH_FLAG){

			rotate_ccw();
			dist_b = VL53L0X_get_dist_mm();
			//dist_a = VL53L0X_get_dist_mm();
			chprintf((BaseSequentialStream *) &SD3, "As: %d \n", dist_a, "Bs: %d \n", dist_b);
			
			if((dist_a < SEARCH_DIST_MIN) && (dist_a > 0))
			{
				chprintf((BaseSequentialStream *) &SD3, "\n\n stop search  \n\n");
				//set_current_state(CENTER_FLAG); steps1 = right_motor_get_pos();
				set_current_state(FINNISH_ROTATION);
				begin_time_measure();
			}
		}
		*/
		chThdSleepMilliseconds(200);
	}
}

void SearchFlag_start(void){
	chThdCreateStatic(waSearchFlag, sizeof(SearchFlag), NORMALPRIO, SearchFlag, NULL);
}


static THD_WORKING_AREA(waCenterFlag, 256);
static THD_FUNCTION(CenterFlag, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	while(1){

		if(get_current_state()==CENTER_FLAG){ // no forward or backward

			rotate_ccw();
			dist_a = VL53L0X_get_dist_mm();
			chprintf((BaseSequentialStream *) &SD3, "As: %d \n", dist_a);
			chprintf((BaseSequentialStream *) &SD3, "Bs: %d \n", dist_b);

			if((dist_a - dist_b) > BIG_DIST_GAP){
				set_current_state(FINNISH_ROTATION); 
			}
		}
		chThdSleepMilliseconds(200);
	}
}

void CenterFlag_start(void){
	chThdCreateStatic(waCenterFlag, sizeof(CenterFlag), NORMALPRIO, CenterFlag, NULL);
}




static THD_WORKING_AREA(waFinnishRota, 256);
static THD_FUNCTION(FinnishRota, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

	while(1){

		if(get_current_state()==FINNISH_ROTATION){

			rotate_cw(); //cw now !!
			dist_updated = VL53L0X_get_dist_mm();

			if((dist_updated - abs((dist_a + dist_b)/2)) <= ROTATION_THRESHOLD){
				halt_motors();
				set_current_state(IDENTIFY_FLAG); 
				//PID control would work, but no need of such precision
			}
		}
		chThdSleepMilliseconds(200);
		/*
		while(get_current_state()==FINNISH_ROTATION){
			rotate_ccw();
			time_b = chVTGetSystemTime();
			if(time_b > (time_a + MS2ST(DELTA_TIME_ROTA))){
				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				//set_current_country(CAT);
				set_current_state(IDENTIFY_FLAG);
			}
		}
		*/
	}
}

void FinnishRota_start(void){
	chThdCreateStatic(waFinnishRota, sizeof(FinnishRota), NORMALPRIO, FinnishRota, NULL);
}




void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}

void toogle_enabled_motors() {
	enabled_motors = !enabled_motors;
}

void send_approach_flag(void){
	chBSemSignal(&approach_flag);
}

void begin_time_measure(void){
	time_a = chVTGetSystemTime();
}
