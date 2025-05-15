#include <ch.h>
#include <hal.h>
#include <chprintf.h>
#include <usbcfg.h>
#include <leds.h> //RGB LED used for interaction with plotImage Python code
#include <audio/play_sound_file.h>

#include "process_image.h"
#include "movement.h"
#include "main.h"
#include "animation.h"
#include "fsm.h"

static uint8_t current_country = NO_COUNTRY;

uint8_t get_current_country(void)
{
    return current_country;
}

void set_current_country(uint8_t country)
{
    current_country = country;
}

void set_all_RGB_LED(uint8_t RED, uint8_t GREEN, uint8_t BLUE)
{
    set_rgb_led(LED2, RED, GREEN, BLUE);
    set_rgb_led(LED4, RED, GREEN, BLUE);
    set_rgb_led(LED6, RED, GREEN, BLUE);
    set_rgb_led(LED8, RED, GREEN, BLUE);
}

void dims_all_RGB_LED_nsec(uint8_t RED, uint8_t GREEN, uint8_t BLUE, uint8_t sec){

    // Integer division
    uint8_t sleep_ms = sec*1000/STEP_DIMMER_INTENSITY;  // 1000 because of sec->ms
    uint8_t decr_r = RED/STEP_DIMMER_INTENSITY;         // could be declared inside the for, but no memory gained
    uint8_t decr_g = GREEN/STEP_DIMMER_INTENSITY;
    uint8_t decr_b = BLUE/STEP_DIMMER_INTENSITY;

    for(uint8_t i=0 ; i<STEP_DIMMER_INTENSITY ; i++){

        if((i*decr_r <= RED) && (i*decr_g <= GREEN) && (i*decr_b <= BLUE))
        {
            set_all_RGB_LED((RED-decr_r*i), (GREEN-decr_g*i), (BLUE-decr_b*i));
        }
        else{
            set_all_RGB_LED(0,0,0);
        }
        chThdSleepMilliseconds(sleep_ms);
    }
}

static THD_WORKING_AREA(waLinkFlagToAnimation, 1024); 
static THD_FUNCTION(LinkFlagToAnimation, arg)
{

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while (1)
    {
        chBSemWait(&linkF2A);

        switch(get_last_valid_flag()){

            case CHINA_FLAG:
                chSysLock();
                set_current_country(CHINA);
                chSysUnlock();
                chprintf((BaseSequentialStream *) &SD3, "\n linkCh\n");
                break;

            case IRAN_FLAG:
                chSysLock();
                set_current_country(IRAN);
                chSysUnlock();
                chprintf((BaseSequentialStream *) &SD3, "\n linkIr\n");
                break;
            
            case RUSSIA_FLAG:
                chSysLock();
                set_current_country(LOVERUSSIA);
                chSysUnlock();
                chprintf((BaseSequentialStream *) &SD3, "\n linkRu\n");
                break;
            
            default:
                chSysLock();
                set_current_country(UNKNOWN);
                chSysUnlock();
                chprintf((BaseSequentialStream *) &SD3, "\n linkNo\n");

        }

        chSysLock();
        set_current_state(PREPARE_NEXT_DETECTION);
        chSysUnlock();
        chBSemSignal(&verifystate);
		chThdYield();
    }
}

void LinkFlagToAnimation_start(void)
{
    chThdCreateStatic(waLinkFlagToAnimation, sizeof(waLinkFlagToAnimation), NORMALPRIO, LinkFlagToAnimation, NULL);
}



static THD_WORKING_AREA(waAnimation, 1024);
static THD_FUNCTION(Animation, arg)
{

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    uint8_t previous_state;
    while (1)
    {
        chSysLock();
        previous_state = get_current_state();
        chSysUnlock();

        // Note: OK if someone wanted to change current_country right now, because chSysLock&Unlock would be used
        switch (current_country){
            case NO_COUNTRY:
                // This case corresponds to when the state is "IDLE"
                dims_all_RGB_LED_nsec(0, 100, 0, 1.5);
                clear_leds();
                break;
                
            case CHINA:
                // To wait the end of the emote before starting a new detection
                chSysLock();
                set_current_state(ANIMATION); 
                chSysUnlock();
                stopCurrentSoundFile();
                waitSoundFileHasFinished();

                // Animation
                playSoundFile("china.wav", SF_SIMPLE_PLAY);
                set_all_RGB_LED(100, 0, 0);
                for (uint8_t j = 0; j < 4; j++)
                {
                    go_forward();
                    chThdSleepMilliseconds(400);
                    go_backward();
                    chThdSleepMilliseconds(400);
                }

                // Preparation for next state
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                chSysLock();
                set_current_country(UNKNOWN);
                set_current_state(PREPARE_NEXT_DETECTION);
                chSysUnlock();
                begin_time_measure();   // The getSystime could only be called here
                break;

            case IRAN: 
                // To wait the end of the emote before starting a new detection
                chSysLock();
                set_current_state(ANIMATION); 
                chSysUnlock();
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                
                // Animation
                playSoundFile("iran.wav", SF_SIMPLE_PLAY);
                for (uint8_t j = 0; j < 8; j++)
                {
                    set_all_RGB_LED(100, 100, 0);
                    rotate_ccw();
                    chThdSleepMilliseconds(200);
                    set_all_RGB_LED(0, 0, 0);
                    rotate_cw();
                    chThdSleepMilliseconds(200);
                    halt_motors();
                }

                // Preparation for next state
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                chSysLock();
                set_current_country(UNKNOWN);
                set_current_state(PREPARE_NEXT_DETECTION);
                chSysUnlock();
                begin_time_measure();   // The getSystime could only be called here, so Lock() not needed
                break;

            case LOVERUSSIA:
                // To wait the end of the emote before starting a new detection
                chSysLock();
                set_current_state(ANIMATION); 
                chSysUnlock(); 
                stopCurrentSoundFile();
                waitSoundFileHasFinished();

                // Animation
                playSoundFile("russia-anthem.wav", SF_SIMPLE_PLAY);
                set_rgb_led(LED2, 100, 0, 0);
                set_rgb_led(LED4, 0, 0, 100);
                set_rgb_led(LED6, 100, 100, 100);
                chThdSleepMilliseconds(9000);

                // Preparation for next state
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                chSysLock();
                set_current_country(UNKNOWN);
                set_current_state(PREPARE_NEXT_DETECTION);
                chSysUnlock();
                begin_time_measure();   // The getSystime could only be called here
                break;
            
            default:  
                // In this case, we want to have the animation *during* the other state
                stopCurrentSoundFile();
                waitSoundFileHasFinished();

                // Animation
                playSoundFile("thinking.wav", SF_SIMPLE_PLAY);
                // Circular animation with LED 1, 3, 5, 7 and RGB LED 2, 4, 6, 8 (set to red)
                // Turns them on and off in a circular way one by one
                for (uint8_t i = 0; i < 3; i++)
                {
                    set_led(LED1, 1);
                    chThdSleepMilliseconds(200);
                    set_led(LED1, 0);
                    set_rgb_led(LED2, 100, 0, 0);
                    chThdSleepMilliseconds(200);
                    set_rgb_led(LED2, 0, 0, 0);
                    set_led(LED3, 1);
                    chThdSleepMilliseconds(200);
                    set_led(LED3, 0);
                    set_rgb_led(LED4, 100, 0, 0);
                    chThdSleepMilliseconds(200);
                    set_rgb_led(LED4, 0, 0, 0);
                    set_led(LED5, 1);
                    chThdSleepMilliseconds(200);
                    set_led(LED5, 0);
                    set_rgb_led(LED6, 100, 0, 0);
                    chThdSleepMilliseconds(200);
                    set_rgb_led(LED6, 0, 0, 0);
                    set_led(LED7, 1);
                    chThdSleepMilliseconds(200);
                    set_led(LED7, 0);
                    set_rgb_led(LED8, 100, 0, 0);
                    chThdSleepMilliseconds(200);
                    set_rgb_led(LED8, 0, 0, 0);

                    i++;
                }

                // Preparation for next state
                // In this case, the state shouldn't be set to "PREPARE_NEXT_DETECTION"
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                break;
        }
        
        // Just to be sure
        stopCurrentSoundFile();
        waitSoundFileHasFinished();
        clear_leds();

        chBSemSignal(&verifystate);

        // Checks periodically if a new country was detetcted
        chThdSleepMilliseconds(500);    
    }
}

void animation_start(void)
{
    chThdCreateStatic(waAnimation, sizeof(waAnimation), NORMALPRIO, Animation, NULL);
}

