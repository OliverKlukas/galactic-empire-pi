#include <conio.h>
#include "graphics.h"
#include "startscreen.h"
#include "../main.h"
#include "../utils/input.h"
#include "../utils/sound.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Draws the start screen.
 *
 * <p>Waits for any button to be pressed to continue to the game.
 *
 */
void startScreen() {
    bgcolor(startBackgroundColor);
    clrscr();
    placeStars(90, COLOR_LIGHTBLUE);
    placeLargeText(4, 4, "GALACTIC", startTextColor);
    placeLargeText(8, 9, "EMPIRE", startTextColor);
    textcolor(startTextColor);

    cputsxy(13, 15, "klukas edition");
    cputsxy(15, 21, "press key");
    cputsxy(9, 23, "F3: sound on or off");

    startMusic(MUSIC_TITLE);
    getKey();
    bgcolor(backgroundColor);
    textcolor(textColor);
}

/**
 * Starts a new page of the rules.
 */
static void startPage(char *title) {
    clrscr();
    textcolor(titleColor);
    cputs(title);
    textcolor(textColor);
    gotoxy(0, 2);
}

/**
 * Waits for the next page.
 *
 * @return - Returns 1 if the player wants to skip the rules.
 */
static unsigned char finishPage() {
    char key;
    textcolor(titleColor);
    cputsxy(0, 24, "any key: next page     s: skip rules");
    textcolor(textColor);
    key = getKey();
    playSound(SOUND_KEY);
    return key == 's';
}

/**
 * Explains the rules of the game.
 */
void showRules() {
    unsigned char i;

    startPage("RULES 1/4: THE GOAL");
    cputs("Conquer worlds with your fleets. When\r\n"
          "the last year is over, the empire with\r\n"
          "the most production and ships wins.\r\n\r\n"
          "Every world builds new ships each year.\r\n"
          "The table shows for each world:\r\n\r\n"
          "  W    its letter on the map\r\n"
          "  Pr   ships it builds per year\r\n"
          "  Shp  ships waiting there\r\n\r\n"
          "Neutral worlds hide their numbers. Send\r\n"
          "ships to find out how strong they are.\r\n\r\n"
          "If you lose all worlds and fleets, you\r\n"
          "are out. The game ends early when only\r\n"
          "one empire is left.");
    if (finishPage()) {
        return;
    }

    startPage("RULES 2/4: YOUR TURN");
    cputs("Send as many fleets as you like:\r\n\r\n"
          "  1. letter of your world  RETURN\r\n"
          "  2. letter of the target  RETURN\r\n"
          "  3. number of ships       RETURN\r\n\r\n"
          "Worlds after t use capital letters.\r\n\r\n"
          "RETURN without letter ends your turn.\r\n"
          "SPACE cancels an order.\r\n\r\n"
          "Fleets fly 2 fields a year, counted\r\n"
          "across and down, but take at least one\r\n"
          "year. They cannot be called back.\r\n\r\n"
          "Attackers slowly tire in battle, so\r\n"
          "bring twice the ships of the defender.\r\n"
          "Any key skips to the result.");
    if (finishPage()) {
        return;
    }

    startPage("RULES 3/4: SPECIAL WORLDS AND EVENTS");
    for (i = FACTORY; i <= WORMHOLE; i++) {
        placeChar(1, i * 2, CHAR_SPECIAL + i, textColor);
    }
    cputsxy(4, 2, "Factory: builds far more ships.");
    cputsxy(4, 4, "Fortress: is easier to defend.");
    cputsxy(4, 6, "Wormhole: fleets that start there");
    cputsxy(4, 7, "fly twice as fast.");
    gotoxy(0, 10);
    cputs("With special events turned on, storms\r\n"
          "delay fleets, shortcuts speed them up,\r\n"
          "crews desert or join you. Worlds can\r\n"
          "boom, fall sick or rebel, and pirates\r\n"
          "may raid you.\r\n\r\n"
          "Rarely, a supernova burns a world or a\r\n"
          "solar storm keeps all fleets at home.");
    if (finishPage()) {
        return;
    }

    startPage("RULES 4/4: PIRATE WARLORDS");
    cputs("Up to three warlords can hide among the\r\n"
          "neutral worlds. They wake up 5 years\r\n"
          "after they are turned on, take neutral\r\n"
          "worlds first and then come for you.\r\n\r\n"
          "Their worlds look neutral until one of\r\n"
          "you attacks them. After that you see\r\n"
          "their color, but never their numbers.\r\n\r\n"
          "Warlords fight each other as well, and\r\n"
          "they can win the game!\r\n\r\n"
          "  F1  warlords on or off, in your turn\r\n"
          "  F3  sound on or off\r\n"
          "  F5  explain special worlds\r\n\r\n"
          "While they are off, their worlds are\r\n"
          "neutral. Turn them on again and they\r\n"
          "get back what nobody has conquered.");
    finishPage();
}
