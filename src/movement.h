#ifndef MOVEMENT_H
#define MOVEMENT_H

#define SEARCH_DIST_MIN         180     // mm, offset included
#define PXTOCM					1570.0f // Experimental value
#define SPEED_TURN              150     //Experimental value
#define SPEED_STRAIGHT          200     //Experimental value
#define TIME_FINISH_ROTA        300     //Experimental value
#define TIME_PREPARE_NEW        1600    //Experimental value


void Movement_start(void);
void set_enabled_motors(bool enable);
void toogle_enabled_motors(void);

void rotate_cw(void);
void rotate_ccw(void);
void go_forward(void);
void go_backward(void);
void halt_motors(void);
void begin_time_measure(void);

#endif /* MOVEMENT_H */