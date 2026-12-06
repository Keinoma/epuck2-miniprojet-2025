#ifndef PROCESS_IMAGE_H
#define PROCESS_IMAGE_H

#define NB_COLOURS_DETECTABLE	4		// RED , GREEN, BLUE , I_DONT_KNOW
#define CONSISTENT_ENOUGH 		5		// Experimental value
#define THRESHOLD_DIFF 			15000	// Experimental value
#define MEAN_BUFFERS 			2		// To detect a colour ->mean over n buffers to avoid errors								
										// ctrl+F in process_image.c "MEAN_BUFFERmax"

#define INCREMENT_LINE 			10		// Experimental value
#define DELTA_INCREMENT			3		// Exprerimental value
#define TOP_LINE_VAL 			150		// Experimental value, according to the distance from the flag
#define MID_LINE_VAL 			260		// Experimental value, according to the distance from the flag
#define BOTTOM_LINE_VAL 		420		// Experimental value, according to the distance from the flag
#define TOP_LINE_LIMIT 			(MID_LINE_VAL-DELTA_INCREMENT*INCREMENT_LINE)		// To make sure the selected_line_val of one 
#define MID_LINE_LIMIT			(BOTTOM_LINE_VAL-DELTA_INCREMENT*INCREMENT_LINE)	// position won't have the value of another position
#define BOTTOM_LINE_LIMIT 		(478-INCREMENT_LINE)	// the camera uses 2 lines, so the limit is 478


enum{
	LINE_IS_RED,
	LINE_IS_GREEN,
	LINE_IS_BLUE, 
	I_DONT_KNOW,
};	// Each colour detectable

enum{
	TOP_LINE,
	MID_LINE,
	BOTTOM_LINE,
	FLAG_VALIDATION,		// A possible use of the 2 remaining bits
};	// Each part (2bits) of the flag

//=========================================== FUNCTION ON ARRAYS
uint8_t max32(uint32_t* tab);		
void nettoyage_de_printemps(void);
void add_for_average(void);
void init_consistency(void);
void actualise_consistency(uint8_t result);
bool verify_consistency(void);

//===================================== FUNCTION ON SELECTED LINE
uint16_t get_selected_line_val(void);
void reset_line_val(void);
void incr_line_val(void);
void incr_line_pos(void);

/*
//========================================================= PRINTS
void announce_consistent_result(uint8_t consistent_result);
void announce_flag_opti(void);
*/

//=============================================== FUNCTION ON FLAG
uint8_t get_last_valid_flag(void);
uint8_t get_color_TOP(uint8_t any_flag);
uint8_t get_color_MID(uint8_t any_flag);
uint8_t get_color_BOTTOM(uint8_t any_flag);
uint8_t get_VALIDATION(uint8_t any_flag);
uint8_t write_on_uint8(uint8_t canevas, uint8_t pos, uint8_t val);
void empty_flag_opti(void);
void build_flag(uint8_t line_pos, uint8_t result);


void process_image_start(void);

#endif /* PROCESS_IMAGE_H */