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
#include "animation.h"

static BSEMAPHORE_DECL(approach_flag, TRUE);
static bool enabled_motors = false;
systime_t time_a = 0;
systime_t time_b = 0;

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

	
    //int16_t speed = 0;
    int16_t speed_correction = 0;

	// so they dont remain uninitialized
    systime_t time = chVTGetSystemTime();

    while(1){

		while(get_current_state()==SEARCH_FLAG){
			
			chprintf((BaseSequentialStream *) &SD3, "\n\n turn  \n\n");
			rotate_ccw();
			//print distance
			chprintf((BaseSequentialStream *) &SD3, "distance: %d mm\n", VL53L0X_get_dist_mm());
			if(VL53L0X_get_dist_mm()<SEARCH_DIST_MIN)
			{
				chprintf((BaseSequentialStream *) &SD3, "\n\n stop search  \n\n");
				set_current_state(FINNISH_ROTATION); // incr_current_state();
				begin_time_measure();
			}		
		} 

		while(get_current_state()==FINNISH_ROTATION){
			rotate_ccw();
			time_b = chVTGetSystemTime();
			if(time_b > (time_a + MS2ST(DELTA_TIME_ROTA))){
				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				//set_current_country(CAT);
				set_current_state(IDENTIFY_FLAG); // incr_current_state();
			}
		}

		while(get_current_state()==PREPARE_NEXT_DETECTION){
			rotate_ccw();
			time_b = chVTGetSystemTime();
			if(time_b > (time_a + MS2ST(DELTA_TIME_ROTA*4))){
				chprintf((BaseSequentialStream *) &SD3, "\n\n rota finished  \n\n");
				halt_motors();
				//set_current_country(CAT);
				set_current_state(SEARCH_FLAG); // incr_current_state();
			}
		}

		while(get_current_state()==CENTER_FLAG){ // no forward or backward
			chprintf((BaseSequentialStream *) &SD3, "\n\n centering  \n\n");
			time = chVTGetSystemTime();
			speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2)); 
			
			if(abs(speed_correction) < ROTATION_THRESHOLD){
				speed_correction = 0;
				set_current_state(IDENTIFY_FLAG); //incr_current_state();
			}
			if (enabled_motors){
				right_motor_set_speed(ROTATION_COEFF * speed_correction);
				left_motor_set_speed(ROTATION_COEFF * speed_correction);
			}
			chThdSleepUntilWindowed(time, time + MS2ST(10)); //100Hz
			// [ms]->[system ticks]
		}

		/*
		while(get_current_state()==APPROACH_FLAG){ // no rotation
			chprintf((BaseSequentialStream *) &SD3, "\n\n approaching  \n\n");
			time = chVTGetSystemTime();
			speed = pi_regulator(VL53L0X_get_dist_mm(), APPROACH_DISTANCE);
			speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2)); 

			if(abs(speed) < SPEED_THRESHOLD){
				speed = 0;
				set_current_state(ANIMATION); //incr_current_state();
			}
			if (enabled_motors){
				right_motor_set_speed(speed);
				left_motor_set_speed(speed);
			}
			chThdSleepUntilWindowed(time, time + MS2ST(10)); //100Hz
			// [ms]2[system ticks]
		}
		*/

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

		/*
		time = chVTGetSystemTime();
		//chprintf((BaseSequentialStream *) &SD3, "-----done searching\n");
		//computes the speed to give to the motors
		//distance_cm is modified by the image processing thread
		speed = pi_regulator(get_distance_cm(), GOAL_DISTANCE);
		//computes a correction factor to let the robot rotate to be in front of the line
		speed_correction = (get_line_position() - (IMAGE_BUFFER_SIZE/2)); // ATTENTION: ici line c'est la ligne verticale imprimée

		//if the line is nearly in front of the camera, don't rotate
		if(abs(speed_correction) < ROTATION_THRESHOLD){
			speed_correction = 0;
		}

		if (enabled_motors){
			//applies the speed from the PI regulator and the correction for the rotation
			right_motor_set_speed(speed - ROTATION_COEFF * speed_correction);
			left_motor_set_speed(speed + ROTATION_COEFF * speed_correction);
		}
		else {
			//stop the motors, but remain enabled
			right_motor_set_speed(0);
			left_motor_set_speed(0);
		}

		//100Hz
		chThdSleepUntilWindowed(time, time + MS2ST(10)); // [ms]2[system ticks]
		*/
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

void begin_time_measure(void){
	time_a = chVTGetSystemTime();
}
/*
void set_still_searching_line(bool set){
	still_searching_line = set;
}
*/