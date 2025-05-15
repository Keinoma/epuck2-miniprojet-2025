#ifndef ANIMATION_H
#define ANIMATION_H

#define CHINA_FLAG              0   // red(encoded with 0) on each line     
#define IRAN_FLAG               13  // 0b 00 00(red) 11(idk) 01(green)
#define RUSSIA_FLAG             11  // 0b 00 00(red) 01(blue) 11(idk)

#define STEP_DIMMER_INTENSITY   10  // Experimental value
#define ENOUGH_TO_SEE_IRAN      16  // Experimental value
#define ENOUGH_TO_SEE_CHINA     4   // Experimental value
#define ENOUGH_TO_SEE_THINKING  3   // Experimental value

enum{
    NO_COUNTRY, 
    CHINA,
    IRAN,
    LOVERUSSIA,
    UNKNOWN,
};  // Each country possible

void animation_start(void);
void LinkFlagToAnimation_start(void);
uint8_t get_current_country(void);
void set_current_country(uint8_t country);
void set_all_RGB_LED(uint8_t RED, uint8_t GREEN, uint8_t BLUE);
void dims_all_RGB_LED_nsec(uint8_t RED, uint8_t GREEN, uint8_t BLUE, uint8_t sec);

#endif /* ANIMATION_H */