#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <motors.h>
#include "conduire.h"

void immobilise_robot(void){
    right_motor_set_speed(0);
    left_motor_set_speed(0);

}

static uint8_t vitesse = SPEED_TOUT_DROIT;

static THD_WORKING_AREA(waConduire, 1024);
static THD_FUNCTION(Conduire, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    //Pr l'instant, juste trouver expérimentalement les val de speed qui nous conviennent
    while(1){

        immobilise_robot();

        volatile uint8_t commande = chSequentialStreamGet((BaseSequentialStream *) &SD3);
		switch (commande){
            case 'W':
            case 'w':
                right_motor_set_speed(vitesse);
                left_motor_set_speed(vitesse);
                break;
            case 'D':
            case 'd':
                right_motor_set_speed(-vitesse);
                left_motor_set_speed(vitesse);
                break;
            case 'A':
            case 'a':
                right_motor_set_speed(vitesse);
                left_motor_set_speed(-vitesse);
                break;
            case 'S':
            case 's':
                right_motor_set_speed(-vitesse);
                left_motor_set_speed(-vitesse);
                break;
            case 'M':
            case 'm':
                toogle_enabled_motors();
            default:
                vitesse = commande;
        }
    }
}

void conduire_start(void){
	chThdCreateStatic(waConduire, sizeof(waConduire), NORMALPRIO, Conduire, NULL);
}