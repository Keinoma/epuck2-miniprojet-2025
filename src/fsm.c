#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <camera/po8030.h>
#include <leds.h>      //RGB LED used for interaction with plotImage Python code

#include "process_image.h"
#include "movement.h"
#include "main.h"
#include "fsm.h"


BSEMAPHORE_DECL(searchflag, TRUE);
BSEMAPHORE_DECL(finishrota, TRUE);
BSEMAPHORE_DECL(identifyflag, TRUE);
//BSEMAPHORE_DECL(animation, TRUE);
BSEMAPHORE_DECL(preparenext, TRUE);
BSEMAPHORE_DECL(verifystate, TRUE);
BSEMAPHORE_DECL(linkF2A, TRUE);
// no static so other file can "wait for them"
// TRUE, so starrt with all threads yet unavailable


static uint8_t current_state = IDLE;

uint8_t get_current_state(void){
    return current_state;
}

void set_current_state(uint8_t state){
    
    current_state=state;

}

static THD_WORKING_AREA(waManagerFSM, 256);
static THD_FUNCTION(ManagerFSM, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while(1){

        chBSemWait(&verifystate);
        
        // To change current_state, chSysLock and unlock is always used
        // So when we switch(current_state), we know that nobody is changing it
        switch(current_state){ 

            case SEARCH_FLAG:
                //chprintf((BaseSequentialStream *) &SD3, "\n\n fsm search \n\n");
                chBSemSignal(&searchflag);
                break;

            case FINISH_ROTATION:
                //chprintf((BaseSequentialStream *) &SD3, "\n\n fsm finish \n\n");
                chBSemSignal(&finishrota);
                break;

            case IDENTIFY_FLAG:
                //chprintf((BaseSequentialStream *) &SD3, "\n\n fsm ident \n\n");
                chBSemSignal(&identifyflag);
                break;

            case LINK_FLAG2ANIMATION:
                chBSemSignal(&linkF2A);
                break;

            case ANIMATION:
                //chprintf((BaseSequentialStream *) &SD3, "\n\n fsm anim \n\n");
                //chBSemSignal(&animation); 
                break;

            case PREPARE_NEXT_DETECTION:
                //chprintf((BaseSequentialStream *) &SD3, "\n\n fsm prep \n\n");
                chBSemSignal(&preparenext);
                break;
        }
        chThdYield();
    }
}

void ManagerFSM_start(void) {
	chThdCreateStatic(waManagerFSM, sizeof(waManagerFSM), NORMALPRIO, ManagerFSM, NULL);
    // NORMALPRIO because: 
    // threads waiting for the sem will be executed as soon as the Manager will Yield 
    //                                  (<=> when his task will be entirely completed)
}