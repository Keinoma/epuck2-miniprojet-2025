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
#define CURRENT_VOLUME 5        //valeur entre 5 et 50

/** Robot wide IPC bus. */
extern messagebus_t bus;

extern parameter_namespace_t parameter_root;

#ifdef __cplusplus
}
#endif

#endif
