#ifndef FSM_H
#define FSM_H

#define IDLE 0x00                   //0b00000000
#define SEARCH_FLAG 0x1             //0b00000001
#define CENTER_FLAG 0x2             //0b00000010
#define IDENTIFY_FLAG 0x4           //0b00000100
#define APPROACH_FLAG 0x8           //0b00001000
#define ANIMATION 0x10              //0b00010000
#define READY_FOR_NEW_FLAG 0x20     //0b00100000
#define FINNISH_ROTATION 0x30       //0b01000000
#define PREPARE_NEXT_DETECTION 0x40 //0b10000000


uint8_t get_current_state(void);
void set_current_state(uint8_t state);

#endif /* FSM_H */