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
BSEMAPHORE_DECL(finishrotation, TRUE);
BSEMAPHORE_DECL(identifyflag, TRUE);
BSEMAPHORE_DECL(animation, TRUE);
BSEMAPHORE_DECL(preparenext, TRUE);
BSEMAPHORE_DECL(changestate, TRUE);
// no static so other file can "wait for them"
// TRUE, so starrt with all threads yet unavailable

static uint8_t current_state = IDLE;

uint8_t get_current_state(void){
    return current_state;
}

void set_current_state(uint8_t state){
    current_state=state;
    chBSemSignal(&changestate);
    // when a thread is done with is task and sets the current_state
    // it will automatically call the Manager's thread

}

/*
static BSEMAPHORE_DECL(image_ready_sem, TRUE);

chBSemSignal(&searchflag);
chBSemSignal(&finishrotation);
chBSemSignal(&identifyflag);
chBSemSignal(&animation);
chBSemSignal(&preparenext);

chBSemWait(&image_ready_sem);
*/

static THD_WORKING_AREA(waManagerFSM, 256);
static THD_FUNCTION(ManagerFSM, arg) {

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while(1){

        chBSemWait(&changestate);

        switch(current_state){

            case SEARCH_FLAG:
                chBSemSignal(&searchflag);
                break;

            case FINNISH_ROTATION:
                chBSemSignal(&searchflag);
                //chBSemSignal(&finishrotation);
                break;

            case FINISH_ROTATION:
                chBSemSignal(&searchflag);
                //chBSemSignal(&finishrotation);
                break;

            case IDENTIFY_FLAG:
                chBSemSignal(&searchflag);
                //chBSemSignal(&identifyflag);
                break;

            case ANIMATION:
                chBSemSignal(&animation);
                break;

            case PREPARE_NEXT_DETECTION:
                chBSemSignal(&searchflag);
                //chBSemSignal(&preparenext);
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