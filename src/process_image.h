#ifndef PROCESS_IMAGE_H
#define PROCESS_IMAGE_H

// Specify the 2 consecutive lines used for tracking the black line
// The line number starts from 0 and ending to PO8030_MAX_HEIGHT - 1. Consult camera/po8030.h
// But as 2 lines will be used, the value of the first line can be higher than PO8030_MAX_HEIGHT - 2
#define USED_LINE 200   		// Must be inside [0..478], according to the above explanations
#define NB_COLOURS_DETECTABLE 3	// 1:RED 2:GREEN 3:BLUE
#define MEAN_BUFFERS 4			// To detect a colour ->mean over n buffers to avoid errors
								// ctrl+F in process_image.c "MEAN_BUFFERmax"
#define CONSISTENT_ENOUGH 8		// Experimentally
#define THRESHOLD_RED 1		// Experimentally
#define THRESHOLD_GREEN 1	// Experimentally
#define THRESHOLD_BLUE 1	// Experimentally
#define I_DONT_KNOW 8
#define TOO_SMALL 7
#define LINE_IS_RED 3			// car le array sera initialiés à {0, 0, 0}
#define LINE_IS_GREEN 4
#define LINE_IS_BLUE 5
#define TOP_LINE_VALUE 310				
#define BOTTOM_LINE_VALUE 40

//List of detection color
typedef enum {
	RED_COLOR,
	GREEN_COLOR,
	BLUE_COLOR,
	DETECT_BIGGEST_INTENSITY,
} color_detection_t;

typedef enum{
	TOP_LINE,
	BOTTOM_LINE,
} line_selection_t;

float get_distance_cm(void);
uint16_t get_line_position(void);
void process_image_start(void);
void select_color_detection(color_detection_t choice_detect_color);

uint8_t max3(uint32_t* tab);		// version avec thresholds
void nettoyage_de_printemps(void);
void announce_consistent_result(uint8_t consistent_result);
void acr_depuis_main(void);
void announce_flag(void);

void add_for_average(void);
void divise_pour_moyenner(void);
void init_consistency(void);
void actualise_consistency(uint8_t result);
bool verify_consistency(void);

void incr_selected_line_value(uint8_t a);
uint16_t get_selected_line_value(void);
void toogle_selected_line(void);

#endif /* PROCESS_IMAGE_H */