#ifndef ANIMATION_H
#define ANIMATION_H

enum{
    CHINA,
    IRAN,
    LOVERUSSIA,
    GREENLAND,
    CAT,
    NO_COUNTRY,
    THINKING,
};

void animation_start(void);
uint8_t get_current_country(void);
void set_current_country(uint8_t country);
void set_all_RGB_LED(uint8_t RED, uint8_t GREEN, uint8_t BLUE);

#endif /* ANIMATION_H */