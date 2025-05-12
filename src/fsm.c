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



static uint8_t current_state = IDLE;

uint8_t get_current_state(void){
    return current_state;
}

void set_current_state(uint8_t state){
    current_state=state;
}

/*
static BSEMAPHORE_DECL(image_ready_sem, TRUE);
chBSemSignal(&image_ready_sem);
chBSemWait(&image_ready_sem);
*/

