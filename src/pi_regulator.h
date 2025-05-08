#ifndef PI_REGULATOR_H
#define PI_REGULATOR_H

//start the PI regulator thread
void pi_regulator_start(void);

//handle motors
void set_enabled_motors(bool enable);
void toogle_enabled_motors(void);
void send_approach_flag(void);
void rotate_cw(void);
void rotate_ccw(void);
void go_forward(void);
void go_backward(void);
void halt_motors(void);
void begin_time_measure(void);
//void set_still_searching_line(bool set);
//void turnAround_start(void);

#endif /* PI_REGULATOR_H */