#include <stdlib.h>
#include <string.h>
#include <6502.h>
#include <conio.h>
#include <peekpoke.h>
#include "graphics.h"
#include "../main.h"


/*****************************************************************************/
/*                        Global graphics variables                          */
/*****************************************************************************/


// Globally used color Palettes.
const unsigned char textColor = COLOR_GRAY3;
const unsigned char backgroundColor = COLOR_BLACK;
const unsigned char playerColors[9] = {
        COLOR_GRAY3, COLOR_LIGHTBLUE, COLOR_YELLOW, COLOR_LIGHTGREEN, COLOR_WHITE, COLOR_CYAN,
        COLOR_LIGHTRED, COLOR_ORANGE, COLOR_PURPLE
};

// Special worlds, empty space, stars and explosion.
static const unsigned char ownCharacters[7][8] = {
        {0x10, 0x10, 0x14, 0x15, 0x7F, 0x6B, 0x7F, 0x00},
        {0x00, 0x5A, 0x7E, 0x3C, 0x3C, 0x24, 0x7E, 0x00},
        {0x3C, 0x42, 0x99, 0xA5, 0xA9, 0x92, 0x40, 0x3C},
        {0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00},
        {0x00, 0x00, 0x10, 0x38, 0x10, 0x00, 0x00, 0x00},
        {0x10, 0x10, 0x28, 0xC6, 0x28, 0x10, 0x10, 0x00},
        {0x91, 0x52, 0x00, 0xC3, 0x18, 0x42, 0x5A, 0x89}
};

// Rounded frame that replaces the original line characters.
static const unsigned char frameCodes[11] = {
        0x40, 0x5D, 0x70, 0x6E, 0x6D, 0x7D, 0x72, 0x71, 0x6B, 0x73, 0x5B
};
static const unsigned char frameCharacters[11][8] = {
        {0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00, 0x00},
        {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},
        {0x00, 0x00, 0x00, 0x07, 0x0F, 0x1C, 0x18, 0x18},
        {0x00, 0x00, 0x00, 0xE0, 0xF0, 0x38, 0x18, 0x18},
        {0x18, 0x18, 0x1C, 0x0F, 0x07, 0x00, 0x00, 0x00},
        {0x18, 0x18, 0x38, 0xF0, 0xE0, 0x00, 0x00, 0x00},
        {0x00, 0x00, 0x00, 0xFF, 0xFF, 0x18, 0x18, 0x18},
        {0x18, 0x18, 0x18, 0xFF, 0xFF, 0x00, 0x00, 0x00},
        {0x18, 0x18, 0x18, 0x1F, 0x1F, 0x18, 0x18, 0x18},
        {0x18, 0x18, 0x18, 0xF8, 0xF8, 0x18, 0x18, 0x18},
        {0x18, 0x18, 0x18, 0xFF, 0xFF, 0x18, 0x18, 0x18}
};

// Outlines of normal worlds, factories, fortresses and wormholes.
static const unsigned char worldShapes[4][8] = {
        {0x7E, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7E},
        {0xE7, 0xE7, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF},
        {0xDB, 0xFF, 0xFF, 0x7E, 0x7E, 0xFF, 0xFF, 0xFF},
        {0x7E, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0x7E}
};

static unsigned char previousMemory;
static unsigned char previousBank;


/*****************************************************************************/
/*                        Global graphics functions                          */
/*****************************************************************************/


/**
 * Copies original characters of the C64, which are hidden behind the I/O area.
 *
 * @param target - Where to copy to.
 * @param character - First character to copy.
 * @param size - Number of bytes.
 */
static void copyOriginal(unsigned char *target, unsigned char character, unsigned size) {
    SEI();
    POKE(0x01, PEEK(0x01) & 0xFB);
    memcpy(target, (unsigned char *) 0xD800 + character * 8, size);
    POKE(0x01, PEEK(0x01) | 0x04);
    CLI();
}

/**
 * Switches to the own characters.
 */
void initCharset() {
    unsigned char i, j;
    unsigned char *target;

    copyOriginal(CHARSET, 0, 2048);
    for (i = 0; i < 11; i++) {
        memcpy(CHARSET + frameCodes[i] * 8, frameCharacters[i], 8);
    }
    memcpy(CHARSET + CHAR_SPECIAL * 8 + 8, ownCharacters, 56);

    // Blocks for large letters, every bit is one quarter.
    target = CHARSET + CHAR_BLOCK * 8;
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 8; j++) {
            *target = j < 4 ? ((i & 8) ? 0xF0 : 0) | ((i & 4) ? 0x0F : 0)
                            : ((i & 2) ? 0xF0 : 0) | ((i & 1) ? 0x0F : 0);
            target++;
        }
    }

    previousBank = PEEK(0xDD00);
    previousMemory = PEEK(0xD018);
    POKE(0xDD00, previousBank & 0xFC);
    POKE(0xD018, 0x38);
    POKE(0x0288, 0xCC);
    clrscr();
}

/**
 * Switches back to the characters of the C64.
 */
void resetCharset() {
    POKE(0xDD00, previousBank);
    POKE(0xD018, previousMemory);
    POKE(0x0288, 0x04);
    clrscr();
}

/**
 * Draws the characters of all worlds in the galaxy.
 *
 * <p>The letter is cut out of the world, wormholes are only an outline.
 */
void createWorldCharacters() {
    unsigned char i, j, special;
    unsigned char letter[8];
    unsigned char *target = CHARSET + CHAR_WORLD * 8;

    for (i = 0; i < numWorlds; i++) {
        copyOriginal(letter, i < 20 ? i + 1 : i + 45, 8);
        special = galaxy[i].special;
        for (j = 0; j < 8; j++) {
            *target = special == WORMHOLE ? worldShapes[special][j] | letter[j]
                                          : worldShapes[special][j] & ~letter[j];
            target++;
        }
    }
}

/**
 * Places a character directly on screen.
 *
 * @param x - X coordinate on screen, 0-39.
 * @param y - Y coordinate on screen, 0-24.
 * @param character - Screen code of the character.
 * @param color - Color of the character.
 */
void placeChar(unsigned char x, unsigned char y, unsigned char character, unsigned char color) {
    unsigned offset = y * 40 + x;
    SCREEN[offset] = character;
    COLORS[offset] = color;
}

/**
 *  Places colored number on screen.
 *
 *  <p>Places the number with its right most x value. Numbers grow with its decimal places to the left.
 *
 * @param x - Right most X coordinate that the number can take, 0-39
 * @param y - Y coordinate on screen, 0-24.
 * @param number - Number that should be plotted, thousands are shortened with a k.
 * @param color - Color of the number.
 */
void placeColoredNumber(unsigned char x, unsigned char y, unsigned number, unsigned char color) {
    if (number > 9999) {
        placeChar(x, y, 11, color);
        x--;
        number /= 1000;
    }
    do {
        placeChar(x, y, number % 10 + '0', color);
        number /= 10;
        x--;
    } while (number > 0);
}

/**
 * Places text in large letters on screen, each one takes 4x4 characters.
 *
 * @param x - X coordinate on screen.
 * @param y - Y coordinate on screen.
 * @param text - Capital letters and spaces.
 * @param color - Color of the text.
 */
void placeLargeText(unsigned char x, unsigned char y, char *text, unsigned char color) {
    unsigned char row, column, upper, lower;
    unsigned char letter[8];

    for (; *text; text++) {
        if (*text != ' ') {
            copyOriginal(letter, *text - 'A' + 65, 8);
            for (row = 0; row < 4; row++) {
                upper = letter[row * 2];
                lower = letter[row * 2 + 1];
                for (column = 0; column < 4; column++) {
                    placeChar(x + column, y + row, CHAR_BLOCK + ((upper >> 6 << 2) | (lower >> 6)), color);
                    upper <<= 2;
                    lower <<= 2;
                }
            }
        }
        x += 4;
    }
}

/**
 * Fills the whole screen with stars.
 *
 * @param number - Number of stars.
 */
void placeStars(unsigned char number) {
    unsigned char i;
    for (i = 0; i < number; i++) {
        placeChar(rand() % 40, rand() % 25, CHAR_SPACE + rand() % 3, (i & 1) ? COLOR_GRAY1 : COLOR_GRAY2);
    }
}

/**
 * Draws an empty frame.
 */
static void drawFrame(unsigned char x, unsigned char y, unsigned char width, unsigned char height) {
    cputcxy(x, y, CH_ULCORNER);
    chline(width - 2);
    cputc(CH_URCORNER);
    cvlinexy(x, y + 1, height - 2);
    cvlinexy(x + width - 1, y + 1, height - 2);
    cputcxy(x, y + height - 1, CH_LLCORNER);
    chline(width - 2);
    cputc(CH_LRCORNER);
}

/**
 * Initializes the standard game graphics.
 */
void initGameGraphics() {
    bgcolor(backgroundColor);
    textcolor(COLOR_GRAY1);
    clrscr();

    // Draw map, text box and table.
    drawFrame(0, 0, MAP_SIZE, MAP_SIZE);
    drawFrame(0, MAP_SIZE, MAP_SIZE, 5);
    drawFrame(TABLE_X, 0, MAP_SIZE, 24);
    cvlinexy(TABLE_X + 9, 1, 22);
    cvlinexy(TABLE_X + 10, 1, 22);
    cputcxy(TABLE_X + 9, 0, CH_TTEE);
    cputc(CH_TTEE);
    cputcxy(TABLE_X + 9, 23, CH_BTEE);
    cputc(CH_BTEE);

    // Draw the table header.
    cputcxy(TABLE_X, 2, CH_LTEE);
    chline(18);
    cputc(CH_RTEE);
    cputcxy(TABLE_X + 9, 2, CH_CROSS);
    cputc(CH_CROSS);
    textcolor(textColor);
    cputsxy(TABLE_X + 1, 1, "W Pr Shp");
    cputsxy(TABLE_X + 11, 1, "W Pr Shp");
}
