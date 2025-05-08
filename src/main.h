#ifndef MAIN_H
#define MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <camera/dcmi_camera.h>
#include <msgbus/messagebus.h>
#include <parameter/parameter.h>


//constants for the differents parts of the project   10.0=double=8B ///10.0f=float=4B
#define IMAGE_BUFFER_SIZE		640
#define HALF_RIGHT (IMAGE_BUFFER_SIZE/2)
#define WIDTH_SLOPE				5
#define MIN_LINE_WIDTH			100

#define PXTOCM					1570.0f //experimental value
#define GOAL_DISTANCE 			9.0f   // =10[cm] in float (=4B)
#define APPROACH_DISTANCE       3.0f
#define MAX_DISTANCE 			25.0f
#define ERROR_THRESHOLD			0.1f	//[cm] because of the noise of the camera

#define KP						800.0f
#define KI 						3.5f	//must not be zero
#define MAX_SUM_ERROR 			(MOTOR_SPEED_LIMIT/KI)
#define SPEED_TURN              150     //Experimental value
#define SPEED_STRAIGHT          200
#define ROTATION_THRESHOLD		10
#define SPEED_THRESHOLD         40
#define ROTATION_COEFF			2 
#define DELTA_TIME_ROTA         400


#define SEARCH_DIST_MIN 150 //en mm, y'a un offset
#define APPROACH_DIST 100 //en mm, y'a un offset

#define CURRENT_VOLUME 5 //valeur entre 5 et 50


//RGB LED used for interaction with plotImage Python code
#define USED_RGB_LED            LED4
#define INTENSITY_RGB_LED       10

/** Robot wide IPC bus. */
extern messagebus_t bus;

extern parameter_namespace_t parameter_root;

void SendUint8ToComputer(uint8_t* data, uint16_t size);

#ifdef __cplusplus
}
#endif

#endif
