#ifndef PROCESS_IMAGE_H
#define PROCESS_IMAGE_H

// Specify the 2 consecutive lines used for tracking the black line
// The line number starts from 0 and ending to PO8030_MAX_HEIGHT - 1. Consult camera/po8030.h
// But as 2 lines will be used, the value of the first line can be higher than PO8030_MAX_HEIGHT - 2
#define USED_LINE 200   // Must be inside [0..478], according to the above explanations

// seuils trouvés expérimentalement   
#define SEUIL_RED 200 			//240 = [11110000]
#define SEUIL_GREEN 200 	
#define SEUIL_BLUE 200 	
#define SEUIL_DIFFERENCE 32		// 16 = [00010000]

//List of detection color
typedef enum {
	RED_COLOR,
	GREEN_COLOR,
	BLUE_COLOR,
	DETECT_BIGGEST_INTENSITY,
} color_detection_t;


float get_distance_cm(void);
uint16_t get_line_position(void);
void process_image_start(void);
void select_color_detection(color_detection_t choice_detect_color);
uint8_t max3(uint32_t tab[]);
void moyenne_intensities(uint16_t nb_pixels);

#endif /* PROCESS_IMAGE_H */