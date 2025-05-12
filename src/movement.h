#ifndef MOVEMENT_H
#define MOVEMENT_H

#define BIG_DIST_GAP 120    //Experimental value, tested on a school table

void PrepNextDetect_start(void);
void SearchFlag_start(void);
void CenterFlag_start(void);
void FinnishRota_start(void);
void PrepNextDetect_start(void);

void set_enabled_motors(bool enable);
void toogle_enabled_motors(void);
void send_approach_flag(void);
void rotate_cw(void);
void rotate_ccw(void);
void go_forward(void);
void go_backward(void);
void halt_motors(void);
void begin_time_measure(void);

#endif /* MOVEMENT_H */