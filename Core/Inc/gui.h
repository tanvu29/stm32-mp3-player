/*
 * gui.h
 *
 *  Created on: Dec 15, 2026
 *      Author: tanvu
 */

#ifndef INC_GUI_H_
#define INC_GUI_H_

#include "u8g2.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    const char *song_title;
    const char *song_artist;

    uint32_t elapsed_seconds;
    uint32_t duration_seconds;

    uint8_t volume;

    bool is_playing;

} DisplayState;


void GUIRender(u8g2_t *u8g2, const DisplayState *state);
bool GUI_IsScrolling(void);
void GUI_AdvanceAnimations(void);

//void DrawPlayback(void);
//void DrawMenu(void);

#endif /* INC_GUI_H_ */
