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


void TextWidget_Init(TextWidget *widget)
{
    widget->text = "";
    widget->scroll_offset = 0;
    widget->text_width = 0;
    widget->initialized = false;
}

void TextWidget_Update(TextWidget *widget, const char *text)
{
    if (text == NULL) {
        text = "";
    }

    if (widget->text == NULL || strcmp(widget->text, text) != 0) {
        widget->text = text;
        widget->scroll_offset = 0;
        widget->initialized = false;
    }
}

void TextWidget_Advance(TextWidget *widget)
{
    if (widget->scroll_mode != TEXT_SCROLL_HORIZONTAL ||
        widget->text_width <= widget->width) {
        return;
    }

    widget->scroll_offset += widget->scroll_speed;

    uint16_t cycle_length =
        widget->text_width + widget->scroll_gap;

    if (widget->scroll_offset >= cycle_length) {
        widget->scroll_offset -= cycle_length;
    }
}

void TextWidget_Draw(u8g2_t *u8g2, TextWidget *widget)
{
    if (widget->text == NULL) {
        return;
    }

    u8g2_SetFont(u8g2, widget->font);

    // Calculate text width once per initialization/update.
    if (!widget->initialized) {
        widget->text_width = u8g2_GetStrWidth(u8g2, widget->text);
        widget->initialized = true;
    }

    int16_t draw_x = (int16_t)widget->x;

    // Text fits: apply alignment.
    if (widget->text_width <= widget->width ||
        widget->scroll_mode == TEXT_SCROLL_NONE) {

        if (widget->text_width <= widget->width) {
            if (widget->alignment == TEXT_ALIGN_CENTER) {
                draw_x += ((int32_t)widget->width -
                           widget->text_width) / 2;
            }
            else if (widget->alignment == TEXT_ALIGN_RIGHT) {
                draw_x += (int32_t)widget->width -
                          widget->text_width;
            }
        }

        u8g2_DrawStr(u8g2, draw_x, widget->y, widget->text);
        return;
    }

    // Text is wider than its region: scroll horizontally.
    u8g2_SetClipWindow(
        u8g2,
        widget->x,
        widget->y - u8g2_GetAscent(u8g2),
        widget->x + widget->width - 1,
        widget->y - u8g2_GetDescent(u8g2)
    );

    uint32_t cycle_length =
        (uint32_t)widget->text_width + widget->scroll_gap;

    int32_t first_x = (int32_t)widget->x - widget->scroll_offset;
    int32_t second_x = first_x + cycle_length;

    u8g2_DrawStr(u8g2, first_x, widget->y, widget->text);
    u8g2_DrawStr(u8g2, second_x, widget->y, widget->text);

    u8g2_SetMaxClipWindow(u8g2);
}

static TextWidget title_widget = {
    .x = 25,
    .y = 75,
    .width = 350,
    .font = u8g2_font_profont29_tr,
    .alignment = TEXT_ALIGN_CENTER,
    .scroll_mode = TEXT_SCROLL_HORIZONTAL,
    .scroll_speed = 1,
    .scroll_gap = 30
};

static TextWidget artist_widget = {
    .x = 25,
    .y = 108,
    .width = 350,
    .font = u8g2_font_profont22_tr,
    .alignment = TEXT_ALIGN_CENTER,
    .scroll_mode = TEXT_SCROLL_HORIZONTAL,
    .scroll_speed = 1,
    .scroll_gap = 30
};


void GUI_AdvanceAnimations(void)
{
	TextWidget_Advance(&title_widget);
	TextWidget_Advance(&artist_widget);
}

bool GUI_IsScrolling(void)
{
    return
        (title_widget.scroll_mode == TEXT_SCROLL_HORIZONTAL &&
         title_widget.text_width > title_widget.width) ||

        (artist_widget.scroll_mode == TEXT_SCROLL_HORIZONTAL &&
         artist_widget.text_width > artist_widget.width);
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
//    u8g2_DrawStr(u8g2, 123, 75, state->song_title);
    TextWidget_Update(&title_widget, state->song_title);
    TextWidget_Draw(u8g2, &title_widget);

    // song artist
//    u8g2_DrawStr(u8g2, 133, 108, state->song_artist);
    TextWidget_Update(&artist_widget, state->song_artist);
	TextWidget_Draw(u8g2, &artist_widget);

    // song timer
	u8g2_SetFont(u8g2, u8g2_font_profont22_tr);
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
