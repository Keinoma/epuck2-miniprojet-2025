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


static THD_WORKING_AREA(waLinkFlagToAnimation, 1024); 
static THD_FUNCTION(LinkFlagToAnimation, arg)
{

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    uint8_t top;
    uint8_t mid;
    uint8_t bottom;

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
                set_current_country(NO_COUNTRY);
                chSysUnlock();
                chprintf((BaseSequentialStream *) &SD3, "\n linkNo\n");

        }
        /*
        top = get_color_TOP(get_last_valid_flag());
        mid = get_color_MID(get_last_valid_flag());
        bottom = get_color_BOTTOM(get_last_valid_flag());

        if(top==LINE_IS_GREEN ||  mid==I_DONT_KNOW ||  bottom==LINE_IS_RED){
            chSysLock();
            set_current_country(CHINA);
            chSysUnlock();
            chprintf((BaseSequentialStream *) &SD3, "\n linkIr\n");
        }
        else if(top==I_DONT_KNOW ||  mid==LINE_IS_BLUE ||  bottom==LINE_IS_RED){
            chSysLock();
            set_current_country(LOVERUSSIA);
            chSysUnlock();
            chprintf((BaseSequentialStream *) &SD3, "\n linkRu\n");
        }
        else if (top==LINE_IS_RED &&  mid==LINE_IS_RED &&  bottom==LINE_IS_RED){
            chSysLock();
            set_current_country(LOVERUSSIA);
            chSysUnlock();
            chprintf((BaseSequentialStream *) &SD3, "\n linkCh\n");
        }
        else{
            chSysLock();
            set_current_country(NO_COUNTRY);
            chSysUnlock();
            chprintf((BaseSequentialStream *) &SD3, "\n linkDef\n");
        }
        */

        chSysLock();
        set_current_state(ANIMATION);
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

    while (1)
    {
        chBSemWait(&animation);
        /*
        pdt test nvelle identification flag
        
        stopCurrentSoundFile();           
        waitSoundFileHasFinished();                                   
        playSoundFile("greenland.wav", SF_SIMPLE_PLAY); 
        */



        // When someone changes current_country, chSysLock & Unlock is always used
        switch (current_country){
            case CHINA: 
                /*
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                playSoundFile("china.wav", SF_SIMPLE_PLAY);
                set_all_RGB_LED(100, 0, 0);

                for (uint8_t j = 0; j < 10; j++)
                {
                    go_forward();
                    chThdSleepMilliseconds(400);
                    go_backward();
                    chThdSleepMilliseconds(400);
                }
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                current_country = NO_COUNTRY;
                set_current_state(PREPARE_NEXT_DETECTION);
                begin_time_measure();
                */
                clear_leds();
                set_all_RGB_LED(100, 0, 0);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(100, 0, 0);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(100, 0, 0);
                chThdSleepMilliseconds(400);
                break;

            case IRAN: 
                /*
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                playSoundFile("iran.wav", SF_SIMPLE_PLAY);

                for (uint8_t j = 0; j < 11; j++)
                {
                    set_all_RGB_LED(100, 100, 0);
                    chThdSleepMilliseconds(200);
                    set_all_RGB_LED(0, 0, 0);
                    chThdSleepMilliseconds(200);
                }
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                current_country = NO_COUNTRY;
                set_current_state(PREPARE_NEXT_DETECTION);
                begin_time_measure();
                */
                clear_leds();
                set_all_RGB_LED(0, 100, 0);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(0, 100, 0);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(0, 100, 0);
                chThdSleepMilliseconds(400);
                break;

            case LOVERUSSIA: 
                /*
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                playSoundFile("russia.wav", SF_SIMPLE_PLAY);

                set_rgb_led(LED2, 100, 0, 0);
                set_rgb_led(LED4, 0, 0, 100);
                set_rgb_led(LED6, 100, 100, 100);
                chThdSleepMilliseconds(4000);
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                current_country = NO_COUNTRY;
                set_current_state(PREPARE_NEXT_DETECTION);
                begin_time_measure();
                */
                clear_leds();
                set_all_RGB_LED(0, 0, 100);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(0, 0, 100);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(0, 0, 100);
                chThdSleepMilliseconds(400);
                break;
            /*
            case GREENLAND: // GREENLAND
                playSoundFile("greenland.wav", SF_SIMPLE_PLAY);

                go_forward();

                chThdSleepMilliseconds(800);

                halt_motors();

                for (uint8_t j = 0; j < 75; j++)
                {
                    set_all_RGB_LED(0, 100, 0);
                    chThdSleepMilliseconds(200);
                    set_all_RGB_LED(0, 0, 0);
                    chThdSleepMilliseconds(200);
                }
                break;
            */

            /*
            case CAT:
                stopCurrentSoundFile();           
                waitSoundFileHasFinished();                                   
                playSoundFile("2023-G16-1.wav", SF_SIMPLE_PLAY); 
                stopCurrentSoundFile();
                waitSoundFileHasFinished();
                clear_leds();
                current_country = NO_COUNTRY;
                set_current_state(PREPARE_NEXT_DETECTION);
                begin_time_measure();
                chprintf((BaseSequentialStream *) &SD3, "\n animation cat:\n");
                break;
            */
            
            default:  
                clear_leds();
                set_all_RGB_LED(50, 50, 50);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(50, 50, 50);
                chThdSleepMilliseconds(400);
                set_all_RGB_LED(50, 50, 50);
                chThdSleepMilliseconds(400);
                break;
        }

        /*
        stopCurrentSoundFile();
        waitSoundFileHasFinished();
        clear_leds();
        */

        clear_leds();
        chSysLock();
        set_current_state(PREPARE_NEXT_DETECTION);
        chSysUnlock();
        begin_time_measure();
        chBSemSignal(&verifystate);
        chThdYield();
    }
}

void animation_start(void)
{
    chThdCreateStatic(waAnimation, sizeof(waAnimation), NORMALPRIO, Animation, NULL);
}

