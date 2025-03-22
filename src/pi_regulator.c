#include <ch.h>
#include <hal.h>
#include <math.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>

#include "pi_regulator.h"
#include "main.h"
#include "process_image.h"

static THD_WORKING_AREA(waPiRegulator, 256);
static THD_FUNCTION(PiRegulator, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    systime_t time;                                         //temps d'acquisition d'une image

    double Kp;

    int16_t pos_voulue;                                     //dist cte à garder entre robot et feuille
    int16_t correction;                                     //donc chemin à faire pour arriver à position voulue
    int16_t speed = 0;
    int16_t pos_prec;                                       //dist précédente par rapprot à feuille
    int16_t pos_actuelle;                                   //dist par rapport à feuille

    while(1){
        time = chVTGetSystemTime();

        correction = Kp*(pos_voulue - pos_actuelle);
        speed = correction/time;
        
        //applies the speed from the PI regulator
		right_motor_set_speed(speed);
		left_motor_set_speed(speed);

        //100Hz
        chThdSleepUntilWindowed(time, time + MS2ST(10));
    }
}

void pi_regulator_start(void){
	chThdCreateStatic(waPiRegulator, sizeof(waPiRegulator), NORMALPRIO, PiRegulator, NULL);
}