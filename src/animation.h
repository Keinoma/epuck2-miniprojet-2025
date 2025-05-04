#ifndef ANIMATION_H
#define ANIMATION_H

enum country
{
    CAT,
    CHINA,
    LOVERUSSIA,
    IRAN,
    GREENLAND
};

void animation_start(void);

uint8_t get_current_animation(void);
void set_current_animation(uint8_t country);

void set_all_RGB_LED(uint8_t RED, uint8_t GREEN, uint8_t BLUE);

#endif /* ANIMATION_H */