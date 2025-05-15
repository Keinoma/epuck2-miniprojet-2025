#ifndef FSM_H
#define FSM_H


enum{
    IDLE,
    SEARCH_FLAG,
    FINISH_ROTATION,
    IDENTIFY_FLAG,
    LINK_FLAG2ANIMATION,
    ANIMATION,
    PREPARE_NEXT_DETECTION,
};  // Each state possible


extern binary_semaphore_t searchflag;
extern binary_semaphore_t finishrota;
extern binary_semaphore_t identifyflag;
//extern binary_semaphore_t animation;
extern binary_semaphore_t preparenext; 
extern binary_semaphore_t verifystate;
extern binary_semaphore_t linkF2A;            

uint8_t get_current_state(void);
void set_current_state(uint8_t state);
void ManagerFSM_start(void);

#endif /* FSM_H */