#ifndef MOVEMENT_H
#define MOVEMENT_H

#define SEARCH_DIST_MIN         180 //en mm, y'a un offset
#define APPROACH_DIST           100 //en mm, y'a un offset
#define PXTOCM					1570.0f //experimental value
#define GOAL_DISTANCE 			9.0f   // =10[cm] in float (=4B)
//#define APPROACH_DISTANCE       3.0f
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
#define TIME_FINISH_ROTA        300     //Experimental value
#define TIME_PREPARE_NEW        1600    //Experimental value


void SearchFlag_start(void);
void FinishRota_start(void);
void PrepareNext_start(void);
void set_enabled_motors(bool enable);
void toogle_enabled_motors(void);

void rotate_cw(void);
void rotate_ccw(void);
void go_forward(void);
void go_backward(void);
void halt_motors(void);
void begin_time_measure(void);

#endif /* MOVEMENT_H */