#include <conio.h>
#include <ctype.h>
#include "graphics.h"
#include "questions.h"
#include "../utils/input.h"
#include "../utils/sound.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Prints a question on an empty screen.
 */
static void startQuestion(char *question) {
    clrscr();
    cputs(question);
    showCursor(1);
}

/**
 * Warns the player about a wrong input.
 */
static void warn(char *warning) {
    playSound(SOUND_ERROR);
    textcolor(COLOR_LIGHTRED);
    cputsxy(0, 2, warning);
    textcolor(textColor);
    pause(90);
    cclearxy(0, 2, 40);
}

/**
 * Asks for a number.
 *
 * @param question - Question that is shown.
 * @param min - Smallest number allowed.
 * @param max - Largest number allowed, up to 99.
 * @param help - Further explanation or an empty string.
 * @return - Returns the number.
 */
unsigned askNumber(char *question, unsigned min, unsigned max, char *help) {
    unsigned number = 0;
    unsigned char numDigits = 0;
    unsigned char maxDigits = max > 9 ? 2 : 1;
    unsigned char x;
    char input;

    startQuestion(question);
    x = wherex();
    cputsxy(0, 4, help);

    // Retrieve digits till enter is hit.
    while (1) {
        gotoxy(x + numDigits, 0);
        input = getKey();
        playSound(SOUND_KEY);
        if (isdigit(input) && numDigits < maxDigits) {
            cputcxy(x + numDigits, 0, input);
            number = number * 10 + input - '0';
            numDigits++;
        } else if (input == CH_DEL && numDigits > 0) {
            numDigits--;
            number /= 10;
            cclearxy(x + numDigits, 0, 1);
        } else if (input == CH_ENTER) {
            if (numDigits > 0 && number >= min && number <= max) {
                break;
            }
            warn("Please enter one of these numbers!");
            cclearxy(x, 0, numDigits);
            numDigits = 0;
            number = 0;
        }
    }
    showCursor(0);
    return number;
}

/**
 * Asks a yes or no question.
 *
 * @param question - Question that is shown.
 * @return - Returns 1 for yes and 0 for no.
 */
unsigned char askYesNo(char *question) {
    unsigned char x, y;
    char input;
    char answer = 0;

    if (*question) {
        startQuestion(question);
    }
    showCursor(1);
    x = wherex();
    y = wherey();

    // Retrieve answer till enter is hit.
    while (1) {
        gotoxy(answer ? x + 1 : x, y);
        input = getKey();
        playSound(SOUND_KEY);
        if (input == 'y' || input == 'n') {
            cputcxy(x, y, input);
            answer = input;
        } else if (input == CH_DEL) {
            cclearxy(x, y, 1);
            answer = 0;
        } else if (input == CH_ENTER && answer) {
            break;
        }
    }
    showCursor(0);
    return answer == 'y';
}

/**
 * Retrieves the name of a player.
 *
 * <p>Only names with 3 letters are accepted.
 *
 * @param player - Number of player.
 * @param name - Where to store the name.
 */
void getPlayerName(unsigned player, char *name) {
    unsigned char numChars = 0;
    char input;

    startQuestion("");
    cprintf("Player number %u is? ", player + 1);

    // Retrieve letters till enter is hit.
    while (1) {
        gotoxy(20 + numChars, 0);
        input = getKey();
        playSound(SOUND_KEY);
        if (isalpha(input) && numChars < 3) {
            cputcxy(20 + numChars, 0, input);
            name[numChars] = input;
            numChars++;
        } else if (input == CH_DEL && numChars > 0) {
            numChars--;
            cclearxy(20 + numChars, 0, 1);
        } else if (input == CH_ENTER) {
            if (numChars == 3) {
                break;
            }
            warn("Name needs to be 3 letters!");
        }
    }
    name[3] = '\0';
    showCursor(0);
}
