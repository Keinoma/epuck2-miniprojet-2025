#ifndef FSM_H
#define FSM_H


enum{
    IDLE,
    SEARCH_FLAG,
    IDENTIFY_FLAG,
    ANIMATION,
    READY_FOR_NEW_FLAG,
    FINISH_ROTATION,
    PREPARE_NEXT_DETECTION,
};


extern binary_semaphore_t searchflag;
extern binary_semaphore_t finishrota;
extern binary_semaphore_t identifyflag;
extern binary_semaphore_t animation;
extern binary_semaphore_t preparenext; 
extern binary_semaphore_t verifystate;                

uint8_t get_current_state(void);
void set_current_state(uint8_t state);
void ManagerFSM_start(void);

#endif /* FSM_H */