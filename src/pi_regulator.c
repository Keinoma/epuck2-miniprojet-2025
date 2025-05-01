#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>

#include "pi_regulator.h"
#include "main.h"
#include "process_image.h"

static BSEMAPHORE_DECL(approach_flag, TRUE);

static bool enabled_motors = false;
static bool still_searching_line = true;

void turn_left(void){
	right_motor_set_speed(SPEED_TURN);
	left_motor_set_speed(-SPEED_TURN);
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

    int16_t speed = 0;
    int16_t speed_correction = 0;

    while(1){
		if(still_searching_line){
			turn_left();
			//chprintf((BaseSequentialStream *) &SD3, "----still searching\n");
			chThdSleepMilliseconds(300);
			
		} else{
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
		}
    }
}

void pi_regulator_start(void) {
	chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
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

void set_still_searching_line(bool set){
	still_searching_line = set;
}