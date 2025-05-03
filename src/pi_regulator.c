#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <sensors/VL53L0X/VL53L0X.h>


#include "pi_regulator.h"
#include "main.h"
#include "process_image.h"
#include "fsm.h"

static BSEMAPHORE_DECL(approach_flag, TRUE);
static bool enabled_motors = false;

void rotate_ccw(void){
	right_motor_set_speed(SPEED_TURN);
	left_motor_set_speed(-SPEED_TURN);
	chprintf((BaseSequentialStream *) &SD3, "\n rotating ccw  \n");
}

void rotate_cw(void){
	right_motor_set_speed(-SPEED_TURN);
	left_motor_set_speed(SPEED_TURN);
	chprintf((BaseSequentialStream *) &SD3, "\n rotating cw  \n");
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

//simple PI regulator implementation
int16_t pi_regulator(float distance, float goal){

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

static THD_WORKING_AREA(waPiRegulator, 256);
static THD_FUNCTION(PiRegulator, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    systime_t time;
	systime_t time_finnish_rota;
    int16_t speed = 0;
    int16_t speed_correction = 0;

    while(1){

		while(get_current_state()==SEARCH_FLAG){
			
			chprintf((BaseSequentialStream *) &SD3, "\n turn  \n");
			rotate_ccw();
			//print distance
			chprintf((BaseSequentialStream *) &SD3, "distance: %d mm\n", VL53L0X_get_dist_mm());
			if(VL53L0X_get_dist_mm()<SEARCH_DIST_MIN)
			{
				chprintf((BaseSequentialStream *) &SD3, "\n\n stop search  \n\n");
				time_finnish_rota = chVTGetSystemTime();
				set_current_state(FINNISH_ROTATION); // incr_current_state();
			}
		}

		while(get_current_state()==FINNISH_ROTATION){
			rotate_ccw();
			systime_t time_ponctuel = chVTGetSystemTime();
			if(time_ponctuel > (time_finnish_rota + MS2ST(700)))
			{
				chprintf((BaseSequentialStream *) &SD3, "\n rota finished  \n");
				halt_motors();
				set_current_state(CENTER_FLAG); // incr_current_state();
			}
			
		}

		while(get_current_state()==CENTER_FLAG){ // no forward or backward
			//chprintf((BaseSequentialStream *) &SD3, "\n centering  \n");
			time = chVTGetSystemTime();
			speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2));
			chprintf((BaseSequentialStream *) &SD3, "\n centering  %d", speed_correction); 
			
			if(abs(speed_correction) < ROTATION_THRESHOLD){
				speed_correction = 0;
				set_current_state(CENTER_FLAG); //incr_current_state();
			}
			if (enabled_motors){
				right_motor_set_speed(-ROTATION_COEFF * speed_correction);
				left_motor_set_speed(ROTATION_COEFF * speed_correction);
			}
			chThdSleepUntilWindowed(time, time + MS2ST(10)); //100Hz
			// [ms]->[system ticks]
		}

		while(get_current_state()==APPROACH_FLAG){ // forward
			//chprintf((BaseSequentialStream *) &SD3, "\n\n approaching  \n\n");
			go_forward();
			if(VL53L0X_get_dist_mm()<APPROACH_DIST)
				{
					chprintf((BaseSequentialStream *) &SD3, "\n\n stop motors  \n\n");
					halt_motors();
					set_current_state(ANIMATION); // incr_current_state();
				}
		}

		chThdYield();
    }
}

void pi_regulator_start(void) {
	chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
}


/*
static THD_WORKING_AREA(waTurnAround, 1024);
static THD_FUNCTION(TurnAround, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;
	while(1){
		while(get_current_state()==SEARCH_FLAG){
		chprintf((BaseSequentialStream *) &SD3, "\n\n turn  \n\n");
		rotate_ccw();
		if(VL53L0X_get_dist_mm()<SEARCH_DIST_MIN){
			halt_motors();
			if(get_current_state()==SEARCH_FLAG){
				set_current_state(CENTER_FLAG); // incr_current_state();
			} 
		}

		chThdYield();
		}
	}
	
}

void turnAround_start(void) {
	chprintf((BaseSequentialStream *) &SD3, "\n\n turn started  \n\n");
	chThdCreateStatic(waTurnAround, sizeof(waTurnAround), NORMALPRIO, TurnAround, NULL);
}
*/

void set_enabled_motors(bool enable) {
	enabled_motors = enable;
}

void toogle_enabled_motors() {
	enabled_motors = !enabled_motors;
}

void send_approach_flag(void){
	chBSemSignal(&approach_flag);
}
