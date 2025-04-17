#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <chprintf.h>

#include <sdio.h>
#include <audio/play_sound_file.h>
#include <audio/play_melody.h>
#include <audio/audio_thread.h>

#include "main.h"

messagebus_t bus;
MUTEX_DECL(bus_lock);
CONDVAR_DECL(bus_condvar);

static void serial_start(void)
{
	static SerialConfig ser_cfg = {
	    115200,
	    0,
	    0,
	    0,
	};

	sdStart(&SD3, &ser_cfg); // UART3.
}

displayHelp()
{
	chprintf((BaseSequentialStream *) &SD3, "\n\n\
Example: Play sounds from files in SD card. \n\
\n\
Consult the README.md file of the code for more informations. \n\
\n\
    - H or h  -> Display these informations \n\
\n\
    - m  -> Set volume to min  \n\
    - M  -> Set volume to MAX  \n\
    - S or s  -> Stop sound  \n\
\n\
    - 1  -> Play sound 2023-G16-1.wav  (from 2023-antonovitch-himmiche)  \n\
    - 2  -> Play sound 2023-G16-2.wav  (from 2023-antonovitch-himmiche)  \n\
    - 3  -> Play sound 2024-1.wav      (from 2024-riachy-filali)  \n\
\n\
    The next commands play the sound 3 but exported at different formats with  \n\
	Audacity (https://www.audacityteam.org/)  \n\
\n\
    - 4  -> Test 24PCM format -> noisy  \n\
    - 5  -> Test 32PCM format -> like 0.5 x speed  \n\
    - 6  -> Test 16kHz 16bits mono -> like 2,56 x speed  \n\
    - 7  -> Test 32kHz 16 bits mono -> like 1,28 x speed  \n\
    - 8  -> Test 16kHz 16 bits stereo -> like 0.5 x speed  \n\
\n\n");
}

int main(void)
{
	halInit();
    chSysInit();
	mpu_init();

	serial_start();

    dac_start();
    sdio_start();
    sdio_connect();
    playMelodyStart();
    playSoundFileStart();
    chThdSleepMilliseconds(200);
    setSoundFileVolume(VOLUME_MAX);

	/*displayHelp();

    //Infinite loop: used here for handling control commands sent from SerialMonitor terminal 
    while (1) {
		// read control commands
        volatile uint8_t ctrl_cmd = chSequentialStreamGet((BaseSequentialStream *) &SD3);
		switch (ctrl_cmd) {
			case '1':
				playSoundFile("2023-G16-1.wav", SF_WAIT_AND_CHANGE);;
				break;
			case '2':
				playSoundFile("2023-G16-2.wav", SF_FORCE_CHANGE);;
				break;
			case '3':
				playSoundFile("2024-1.wav", SF_WAIT_AND_CHANGE);;
				break;
			case '4':
				playSoundFile("2024-1-24PCM.wav", SF_FORCE_CHANGE);;
				break;
			case '5':
				playSoundFile("2024-1-32PCM.wav", SF_WAIT_AND_CHANGE);;
				break;
			case '6':
				playSoundFile("2024-1-16kHz.wav", SF_WAIT_AND_CHANGE);;
				break;
			case '7':
				playSoundFile("2024-1-32kHz.wav", SF_WAIT_AND_CHANGE);;
				break;
			case '8':
				playSoundFile("2024-1-stereo.wav", SF_WAIT_AND_CHANGE);;
				break;
			case 'M':
                setSoundFileVolume(VOLUME_MAX);
				break;
			case 'm':
                setSoundFileVolume(VOLUME_MIN);
				break;
			case 'S':
			case 's':
				stopCurrentSoundFile();
                waitSoundFileHasFinished();
				break;
			case 'h':
			case 'H':
				displayHelp();
				break;
		}
    	//waits 0.2 second
		chThdSleepMilliseconds(200);
    }*/

	while(1){
		volatile uint8_t ma_commande = chSequentialStreamGet((BaseSequentialStream *) &SD3);
		switch (ma_commande) {
			case '1':
				chprintf((BaseSequentialStream *) &SD3, "rouge");
				break;
			case '2':
				chprintf((BaseSequentialStream *) &SD3, "vert");
				break;
			case '3':
				chprintf((BaseSequentialStream *) &SD3, "bleu");
				break;
			}
    	//waits 0.2 second
		chThdSleepMilliseconds(200);
   }
}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void)
{
    chSysHalt("Stack smashing detected");
}
