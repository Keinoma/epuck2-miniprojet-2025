#ifndef PROCESS_IMAGE_H
#define PROCESS_IMAGE_H

// Specify the 2 consecutive lines used for tracking the black line
// The line number starts from 0 and ending to PO8030_MAX_HEIGHT - 1. Consult camera/po8030.h
// But as 2 lines will be used, the value of the first line can be higher than PO8030_MAX_HEIGHT - 2
#define USED_LINE 200   		// Must be inside [0..478], according to the above explanations
#define TOP_LINE_VALUE 150	
#define MID_LINE_VALUE 260			
#define BOTTOM_LINE_VALUE 420
#define INCREMENT_LINE 10
#define ENOUGH_TOP_LINES (2*INCREMENT_LINE*ENOUGH_COLOR_REPETITION)
#define AROUND_LINE_VAL

#define NB_COLOURS_DETECTABLE 5		// RED , GREEN, BLUE, TOO_SMALL , I_DONT_KNOW
#define CONSISTENT_ENOUGH 5			// Experimental value
#define THRESHOLD_DIFF 15000		// Experimental value
#define ENOUGH_COLOR_REPETITION 3	// Experimental value
#define TOO_MANY_ATTEMPTS		7	// Experimental value
#define MEAN_BUFFERS 2				// To detect a colour ->mean over n buffers to avoid errors								
									// ctrl+F in process_image.c "MEAN_BUFFERmax"

/*
#define LINE_IS_RED 0
#define LINE_IS_GREEN 1
#define LINE_IS_BLUE 2
#define I_DONT_KNOW 8
#define TOO_SMALL 7
*/


enum{
	LINE_IS_RED,
	LINE_IS_GREEN,
	LINE_IS_BLUE, 
	TOO_SMALL,
	I_DONT_KNOW,
};

typedef enum {
	RED_COLOR,
	GREEN_COLOR,
	BLUE_COLOR,
	DETECT_BIGGEST_INTENSITY,
} color_detection_t;

typedef enum{
	TOP_LINE,
	MID_LINE,
	BOTTOM_LINE,
} line_selection_t;


//extern thread_reference_t refCamera;

float get_distance_cm(void);
uint16_t get_line_position(void);
void process_image_start(void);

uint8_t max3(uint32_t* tab);		// version avec thresholds
void nettoyage_de_printemps(void);
void announce_consistent_result(uint8_t consistent_result);
void announce_flag_v1(void);
void announce_flag(void);
void empty_flag(void);

void add_for_average(void);
void init_consistency(void);
void actualise_consistency(uint8_t result);
bool verify_consistency(void);

void incr_selected_line(void);
uint16_t get_selected_line_value(void);
void toogle_selected_line(void);
void reset_line_value(void);

#endif /* PROCESS_IMAGE_H */