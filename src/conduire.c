#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <motors.h>
#include "conduire.h"
#include "pi_regulator.h"

void immobilise_robot(void){
    right_motor_set_speed(0);
    left_motor_set_speed(0);

}

static uint16_t vitesse = SPEED_TOUT_DROIT;


static THD_WORKING_AREA(waConduire, 1024);
static THD_FUNCTION(Conduire, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    //Pr l'instant, val de speed qui nous conviennent trouvées expérimentalement 
    while(1){

        immobilise_robot();

        volatile uint8_t commande = chSequentialStreamGet((BaseSequentialStream *) &SD3);
		switch (commande){
            case 'W':
            case 'w':
                right_motor_set_speed(vitesse);
                left_motor_set_speed(vitesse);
				chprintf((BaseSequentialStream *) &SD3, "vitesse: %d", vitesse);
                break;
            case 'D':
            case 'd':
                right_motor_set_speed(-vitesse);
                left_motor_set_speed(vitesse);
				chprintf((BaseSequentialStream *) &SD3, "vitesse: %d", vitesse);
                break;
            case 'A':
            case 'a':
                right_motor_set_speed(vitesse);
                left_motor_set_speed(-vitesse);
				chprintf((BaseSequentialStream *) &SD3, "vitesse: %d", vitesse);
                break;
            case 'S':
            case 's':
                right_motor_set_speed(-vitesse);
                left_motor_set_speed(-vitesse);
				chprintf((BaseSequentialStream *) &SD3, "vitesse: %d", vitesse);
                break;
            case 'M':
            case 'm':
                toogle_enabled_motors();
            case 'I':
            case 'i':
                immobilise_robot();
        }
		chThdSleepMilliseconds(500);
    }
}

void Conduire_start(void){
	chThdCreateStatic(waConduire, sizeof(waConduire), NORMALPRIO, Conduire, NULL);
}