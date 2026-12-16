/*
 * gui.c
 *
 *  Created on: Dec 15, 2026
 *      Author: tanvu
 */

#include "gui.h"
#include "main.h"
#include "images.h"
#include <stdio.h>
#include <string.h>

#define LCD_WIDTH 400
#define LCD_HEIGHT 240

#define SCROLL_REGION_WIDTH  350
#define SCROLL_GAP           70
#define GUI_TEXT_MAX_LEN     128

typedef struct {
    char text[GUI_TEXT_MAX_LEN];
    int16_t offset;
    uint16_t text_width;
    uint8_t active;
} ScrollState;

static ScrollState title_scroll = {0};
static ScrollState artist_scroll = {0};


bool GUI_IsScrolling(void)
{
    return title_scroll.active || artist_scroll.active;
}


static void DrawCenteredText(
    u8g2_t *u8g2,
    const char *text,
    uint8_t y)
{
    uint16_t text_width = u8g2_GetStrWidth(u8g2, text);

    uint16_t x = (LCD_WIDTH - text_width) / 2;

    u8g2_DrawStr(u8g2, x, y, text);
}


static void DrawScrollingText(
    u8g2_t *u8g2,
    ScrollState *scroll,
    const char *text,
    uint8_t y)
{
    char new_text[GUI_TEXT_MAX_LEN];

    if (text == NULL) {
        text = "";
    }

    snprintf(new_text, sizeof(new_text), "%s", text);

    // Reset scrolling when the displayed text changes.
    if (strcmp(scroll->text, new_text) != 0) {
        snprintf(scroll->text, sizeof(scroll->text), "%s", new_text);

        scroll->offset = 0;
        scroll->text_width = u8g2_GetStrWidth(u8g2, scroll->text);
        scroll->active = (scroll->text_width > SCROLL_REGION_WIDTH);
    }

    uint16_t region_x = (LCD_WIDTH - SCROLL_REGION_WIDTH) / 2;

    // Text fits: simply center it.
    if (!scroll->active) {
        uint16_t text_x =
            region_x + (SCROLL_REGION_WIDTH - scroll->text_width) / 2;

        u8g2_DrawStr(u8g2, text_x, y, scroll->text);
        return;
    }

    // Text is wider than the available region: scroll it.
    u8g2_SetClipWindow(
        u8g2,
        region_x,
        0,
        region_x + SCROLL_REGION_WIDTH - 1,
        LCD_HEIGHT - 1
    );

    // Draw first copy.
    u8g2_DrawStr(
        u8g2,
        region_x - scroll->offset,
        y,
        scroll->text
    );

    // Draw second copy immediately after the first.
    u8g2_DrawStr(
        u8g2,
        region_x + scroll->text_width + SCROLL_GAP - scroll->offset,
        y,
        scroll->text
    );

    u8g2_SetMaxClipWindow(u8g2);
}


static void AdvanceScroll(ScrollState *scroll)
{
    if (!scroll->active) {
        return;
    }

    scroll->offset++;

    if (scroll->offset >= scroll->text_width + SCROLL_GAP) {
        scroll->offset = 0;
    }
}

void GUI_AdvanceAnimations(void)
{
    AdvanceScroll(&title_scroll);
    AdvanceScroll(&artist_scroll);
}

static void DrawSongInformation(
    u8g2_t *u8g2,
    const DisplayState *state)
{
	/*
	displays song title, artist, and timer
	*/

    char time_string[16];

    uint32_t elapsed_min = state->elapsed_seconds / 60;
    uint32_t elapsed_sec = state->elapsed_seconds % 60;

    uint32_t duration_min = state->duration_seconds / 60;
    uint32_t duration_sec = state->duration_seconds % 60;

    snprintf(
        time_string,
        sizeof(time_string),
        "%lu:%02lu / %lu:%02lu",
        (unsigned long)elapsed_min,
        (unsigned long)elapsed_sec,
        (unsigned long)duration_min,
        (unsigned long)duration_sec
    );

    // song title
    u8g2_SetFont(u8g2, u8g2_font_profont29_tr);
//    u8g2_DrawStr(u8g2, 123, 75, state->song_title);
    DrawScrollingText(u8g2, &title_scroll, state->song_title, 75);

    // song artist
    u8g2_SetFont(u8g2, u8g2_font_profont22_tr);
//    u8g2_DrawStr(u8g2, 133, 108, state->song_artist);
    DrawScrollingText(u8g2, &artist_scroll, state->song_artist, 108);

    // song timer
    u8g2_DrawStr(u8g2, 135, 166, time_string);
}


static void DrawPlaybackControls(
    u8g2_t *u8g2,
    const DisplayState *state) {
	// next
	u8g2_DrawXBM(u8g2, 233, 184, 29, 30, image_next_bits);

	// prev
	u8g2_DrawXBM(u8g2, 137, 184, 29, 30, image_prev_bits);

	// play/pause
	u8g2_DrawXBM(u8g2, 186, 184, 29, 30, image_pause_bits);
}


static void DrawVolumeControls(
    u8g2_t *u8g2,
    const DisplayState *state) {
	// volume bar
	u8g2_DrawFrame(u8g2, 383, 60, 7, 112);
	// current volume
	u8g2_DrawBox(u8g2, 383, 134, 6, 38);
}

static void DrawProgressBar(
    u8g2_t *u8g2,
    const DisplayState *state) {
	// song duration bar
	u8g2_DrawFrame(u8g2, 70, 129, 260, 8);
	// song progress bar
	u8g2_DrawBox(u8g2, 71, 130, 71, 7);
}

void GUIRender(
	u8g2_t *u8g2,
    const DisplayState *state) {
	DrawSongInformation(u8g2, state);
	DrawPlaybackControls(u8g2, state);
	DrawVolumeControls(u8g2, state);
	DrawProgressBar(u8g2, state);
}


// playback

//void DrawPlayback(void) {
//	u8g2_SetBitmapMode(&u8g2, 1);
//	u8g2_SetFontMode(&u8g2, 1);
//
//	// Volup
//	u8g2_DrawXBM(&u8g2, 283, 11, 29, 22, image_Volup_bits);
//	// Voldwn
//	u8g2_DrawXBM(&u8g2, 324, 11, 22, 22, image_Voldwn_bits);
//	// Voldwn
//	u8g2_DrawXBM(&u8g2, 358, 11, 22, 22, image_Voloff_bits);
//	// next
//	u8g2_DrawXBM(&u8g2, 233, 184, 29, 30, image_next_bits);
//	// prev
//	u8g2_DrawXBM(&u8g2, 137, 184, 29, 30, image_prev_bits);
//	// pause
//	u8g2_DrawXBM(&u8g2, 186, 184, 29, 30, image_pause_bits);
//	// song duration bar
//	u8g2_DrawFrame(&u8g2, 70, 129, 260, 8);
//	// song progress bar
//	u8g2_DrawBox(&u8g2, 71, 130, 71, 7);
//	// song title
//	u8g2_SetFont(&u8g2, u8g2_font_profont29_tr);
//	u8g2_DrawStr(&u8g2, 123, 75, "Song Title");
//	// song artist
//	u8g2_SetFont(&u8g2, u8g2_font_profont22_tr);
//	u8g2_DrawStr(&u8g2, 133, 108, "Song Artist");
//	// song timer
//	u8g2_DrawStr(&u8g2, 135, 166, "0:41 / 3:04");
//	// volume bar
//	u8g2_DrawFrame(&u8g2, 383, 60, 7, 112);
//	// current volume
//	u8g2_DrawBox(&u8g2, 383, 134, 6, 38);
//	u8g2_SendBuffer(&u8g2);
//}


// menu

//void DrawMenu(void) {
//	u8g2_SetBitmapMode(&u8g2, 1);
//	u8g2_SetFontMode(&u8g2, 1);
//
//	// string 17
//	u8g2_SetFont(&u8g2, u8g2_font_profont22_tr);
//	u8g2_DrawStr(&u8g2, 25, 50, "Song1.mp3");
//	// string 17
//	u8g2_DrawStr(&u8g2, 26, 80, "Song2.mp3");
//	// string 17
//	u8g2_DrawStr(&u8g2, 26, 110, "Song3.mp3");
//	// string 17
//	u8g2_DrawStr(&u8g2, 26, 140, "Song4.mp3");
//	// string 17
//	u8g2_DrawStr(&u8g2, 26, 170, "Song5.mp3");
//	// string 17
//	u8g2_DrawStr(&u8g2, 26, 200, "Song6.mp3");
//	// rect 23
//	u8g2_DrawRFrame(&u8g2, 15, 119, 370, 30, 5);
//	// ButtonUp
//	u8g2_DrawXBM(&u8g2, 186, 7, 26, 15, image_ButtonUp_bits);
//	// ButtonDown
//	u8g2_DrawXBM(&u8g2, 187, 219, 26, 15, image_ButtonDown_bits);
//	// rect 23
//	u8g2_DrawRFrame(&u8g2, 16, 120, 368, 28, 5);
//	// paint 29
//	u8g2_DrawXBM(&u8g2, 16, 120, 3, 28, image_paint_29_bits);
//	// paint 30
//	u8g2_DrawXBM(&u8g2, 381, 120, 3, 28, image_paint_30_bits);
//	u8g2_SendBuffer(&u8g2);
//}
