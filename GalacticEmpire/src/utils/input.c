#include <conio.h>
#include <peekpoke.h>
#include "input.h"
#include "sound.h"
#include "../graphics/graphics.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


static unsigned char cursorVisible = 0;

/**
 * Turns the input cursor on or off.
 *
 * @param visible - 1 for on and 0 for off.
 */
void showCursor(unsigned char visible) {
    cursorVisible = visible;
}

/**
 * Reads a pressed key and handles the mute key.
 *
 * @return - Returns the key or 0 if there is none to handle.
 */
static char readKey() {
    char key;
    updateMusic();
    if (!kbhit()) {
        return 0;
    }
    key = cgetc();
    if (key == CH_F3) {
        toggleMute();
        return 0;
    }
    return key;
}

/**
 * Waits for a key, music continues to play.
 *
 * @return - Returns the pressed key.
 */
char getKey() {
    char key;
    unsigned char x = wherex();
    unsigned char y = wherey();

    if (cursorVisible) {
        placeChar(x, y, 0xA0, textColor);
    }
    do {
        key = readKey();
    } while (key == 0);
    if (cursorVisible) {
        placeChar(x, y, ' ', textColor);
    }
    return key;
}

/**
 * Waits for a number of 1/60 seconds.
 *
 * @param jiffies - Time to wait.
 * @return - Returns 1 if it was skipped with a key.
 */
unsigned char pause(unsigned jiffies) {
    unsigned char now;
    unsigned char last = PEEK(0xA2);

    while (jiffies > 0) {
        if (readKey()) {
            return 1;
        }
        now = PEEK(0xA2);
        if (now != last) {
            last = now;
            jiffies--;
        }
    }
    return 0;
}
