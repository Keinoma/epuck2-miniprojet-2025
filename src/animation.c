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

static uint8_t current_country = CAT;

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

static THD_WORKING_AREA(waAnimation, 1024);
static THD_FUNCTION(Animation, arg)
{

    chRegSetThreadName(__FUNCTION__);
    (void)arg;

    while (1)
    {
        /*
        pdt test nvelle identification flag
        
        stopCurrentSoundFile();           
        waitSoundFileHasFinished();                                   
        playSoundFile("greenland.wav", SF_SIMPLE_PLAY); 
        */

        chBSemWait(&animation);

        switch (current_country){
            case CHINA: 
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
                break;

            case IRAN: 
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
                break;

            case LOVERUSSIA: 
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
                break;

            case THINKING:
                playSoundFile("thinking.wav", SF_SIMPLE_PLAY);

                // Circular animation with LED 1, 3, 5, 7 and RGB LED 2, 4, 6, 8 (set to red)
                // Turns them on and off in a circular way one by one

                for (size_t i = 0; i < 10; i++)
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
                }
            break;
        }

        /*
        stopCurrentSoundFile();
        waitSoundFileHasFinished();
        clear_leds();
        */
            
        chBSemSignal(&verifystate);
        chThdYield(); 
    }
}

void animation_start(void)
{
    chThdCreateStatic(waAnimation, sizeof(waAnimation), NORMALPRIO, Animation, NULL);
}
