#include <stdlib.h>
#include <conio.h>
#include <ctype.h>
#include "graphics.h"
#include "map.h"
#include "../main.h"
#include "../logic/warlord.h"
#include "../utils/input.h"
#include "../utils/sound.h"
#include "box.h"

#define INPUT_CANCELLED -1
#define INPUT_WARLORDS -2

static char inputText[6];

// Ships that are left in the current fight.
static unsigned attackerShips;
static unsigned defenderShips;


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 *  Deletes current text in input field.
 */
void clearTextIOField() {
    cclearxy(TEXT_X, TEXT_Y, TEXT_WIDTH);
    cclearxy(TEXT_X, TEXT_Y + 1, TEXT_WIDTH);
    cclearxy(TEXT_X, TEXT_Y + 2, TEXT_WIDTH);
}

/**
 * Shows up to three lines of text with a maximum of 18 characters.
 */
void showText(char *line1, char *line2, char *line3) {
    clearTextIOField();
    cputsxy(TEXT_X, TEXT_Y, line1);
    cputsxy(TEXT_X, TEXT_Y + 1, line2);
    cputsxy(TEXT_X, TEXT_Y + 2, line3);
}

/**
 * Shows a message for some seconds with a sound.
 */
void showMessage(char *line1, char *line2, char *line3, unsigned char sound) {
    showText(line1, line2, line3);
    playSound(sound);
    pause(sound == SOUND_ERROR ? 90 : 180);
    clearTextIOField();
}

/**
 * Writes the letter of a world in the color of its known owner.
 */
static void putWorld(unsigned char index) {
    textcolor(playerColors[visibleOwner(index)]);
    cputc(index < 20 ? 'a' + index : 'A' + index - 20);
    textcolor(textColor);
}

/**
 * Shows a message about a world.
 *
 * @param line1 - Text that is followed by the letter of the world.
 * @param index - Index of the world.
 * @param line2 - Text in the second line.
 * @param sound - Sound to play.
 */
void showWorldMessage(char *line1, unsigned char index, char *line2, unsigned char sound) {
    showText("", line2, "");
    cputsxy(TEXT_X, TEXT_Y, line1);
    putWorld(index);
    playSound(sound);
    pause(180);
    clearTextIOField();
}

/**
 * Converts planet letter 'a', 'b' etc to index in galaxy struct 0 1 2.
 *
 * @param planetLetter Char planet letter, e.g. 'a', 'b'
 * @return Returns index in galaxy struct 0 1 2 or -1 if there is no such planet.
 */
int convertPlanetLetterToNumberIndex(char planetLetter) {
    int index = -1;
    if (planetLetter >= 'a' && planetLetter <= 't') {
        index = planetLetter - 'a';
    } else if (planetLetter >= 'A' && planetLetter <= 'T') {
        index = planetLetter - 'A' + 20;
    }
    return index < (int) numWorlds ? index : -1;
}

/**
 * Explains the special worlds until a key is pressed.
 */
static void showLegend() {
    unsigned char i;
    showText("  Factory: +ships", "  Fortress: safer", "  Wormhole: faster");
    for (i = FACTORY; i <= WORMHOLE; i++) {
        placeChar(TEXT_X, TEXT_Y + i - 1, CHAR_SPECIAL + i, COLOR_WHITE);
    }
    getKey();
}

/**
 * Shows a question to a player.
 */
static void showPrompt(unsigned char player, char *question) {
    showText("Admiral ", question, ">         F5: help");
    gotoxy(TEXT_X + 8, TEXT_Y);
    textcolor(playerColors[player]);
    cputs(playerNames[player]);
    textcolor(textColor);
    cputc(':');
    showCursor(1);
}

/**
 * Asks a player and reads the answer into inputText.
 *
 * @param player - Current active player.
 * @param question - Question that is shown.
 * @param maxChars - Maximum length of the answer.
 * @return Returns length of the answer or a negative code for special keys.
 */
static int readAnswer(unsigned char player, char *question, unsigned char maxChars) {
    unsigned char numChars = 0;
    int result = 0;
    char input;

    showPrompt(player, question);
    while (1) {
        gotoxy(TEXT_X + 2 + numChars, TEXT_Y + 2);
        input = getKey();
        if (input == CH_ENTER) {
            result = numChars;
            break;
        } else if (input == ' ') {
            result = INPUT_CANCELLED;
            break;
        } else if (input == CH_F1) {
            result = INPUT_WARLORDS;
            break;
        } else if (input == CH_F5) {
            showCursor(0);
            showLegend();
            showPrompt(player, question);
            numChars = 0;
        } else if (input == CH_DEL && numChars > 0) {
            numChars--;
            cputcxy(TEXT_X + 2 + numChars, TEXT_Y + 2, ' ');
        } else if (numChars < maxChars && isalnum(input)) {
            cputcxy(TEXT_X + 2 + numChars, TEXT_Y + 2, input);
            inputText[numChars] = input;
            numChars++;
            playSound(SOUND_KEY);
        } else {
            playSound(SOUND_ERROR);
        }
    }
    inputText[numChars] = '\0';
    showCursor(0);
    return result;
}

/**
 * Converts the answer to a number of ships.
 *
 * @param available - Number of ships on the world.
 * @return Returns number of ships or 0 for a wrong input.
 */
static unsigned readShips(unsigned available) {
    unsigned char i;
    long number = 0;

    for (i = 0; inputText[i]; i++) {
        if (!isdigit(inputText[i])) {
            showMessage("Wrong input!", "Numbers only!", "", SOUND_ERROR);
            return 0;
        }
        number = number * 10 + inputText[i] - '0';
    }
    if (number > available) {
        showMessage("Wrong input!", "Not enough ships!", "", SOUND_ERROR);
        return 0;
    }
    if (number > 30000) {
        number = 30000;
    }
    return number;
}

/**
 * Retrieves the next order of a player.
 *
 * @param player - Current active player.
 * @return - Returns [origin, destination, ships], origin is -1 if the player ends the turn.
 */
int *retrieveInputs(unsigned char player) {
    static int inputs[3];
    int answer;

    while (1) {
        // 1st question: Origin
        answer = readAnswer(player, "Origin of fleet ?", 1);
        if (answer == INPUT_WARLORDS) {
            toggleWarlords();
            continue;
        } else if (answer == INPUT_CANCELLED) {
            continue;
        } else if (answer == 0) {
            showText("End turn?", "RETURN: yes", "other key: no");
            if (getKey() == CH_ENTER) {
                clearTextIOField();
                inputs[0] = -1;
                return inputs;
            }
            continue;
        }
        inputs[0] = convertPlanetLetterToNumberIndex(inputText[0]);
        if (inputs[0] < 0) {
            showMessage("Wrong input!", "No such world!", "", SOUND_ERROR);
            continue;
        } else if (galaxy[inputs[0]].owner != player) {
            showMessage("Wrong input!", "Not your world!", "", SOUND_ERROR);
            continue;
        }

        // 2nd question: Destination
        do {
            answer = readAnswer(player, "Destination ?", 1);
            if (answer < 0) {
                break;
            }
            inputs[1] = answer ? convertPlanetLetterToNumberIndex(inputText[0]) : -1;
            if (inputs[1] < 0) {
                showMessage("Wrong input!", "No such world!", "", SOUND_ERROR);
            } else if (inputs[1] == inputs[0]) {
                showMessage("Wrong input!", "Origin = Dest!", "", SOUND_ERROR);
                inputs[1] = -1;
            }
        } while (inputs[1] < 0);
        if (answer < 0) {
            continue;
        }

        // 3rd question: # ships
        do {
            answer = readAnswer(player, "# Ships ?", 5);
            if (answer < 0) {
                break;
            }
            inputs[2] = readShips(galaxy[inputs[0]].ships);
        } while (inputs[2] == 0);
        if (answer < 0) {
            continue;
        }
        clearTextIOField();
        return inputs;
    }
}

/**
 * Displays reinforcements arriving at planets.
 *
 * @param player - Owner of the fleet.
 * @param index - Index of the world.
 * @param nShips - Number of ships.
 */
void displayReinforcements(unsigned char player, unsigned char index, unsigned nShips) {
    showText("World ", "", "");
    gotoxy(TEXT_X + 6, TEXT_Y);
    putWorld(index);
    cputs(": ");
    textcolor(playerColors[player]);
    cprintf("%u", nShips);
    textcolor(textColor);
    cputsxy(TEXT_X, TEXT_Y + 1, "ships arrived!");
    playSound(SOUND_ARRIVAL);
    pause(90);
    clearTextIOField();
}

/**
 * Prints the ships that are left on both sides.
 */
static void printFight(unsigned char attacker, unsigned char defender) {
    gotoxy(TEXT_X, TEXT_Y);
    textcolor(playerColors[attacker]);
    cprintf("Attacker: %-5u", attackerShips);
    gotoxy(TEXT_X, TEXT_Y + 1);
    textcolor(playerColors[defender]);
    cprintf("Defender: %-5u", defenderShips);
    textcolor(textColor);
}

/**
 * Fights until one side has no ships left.
 *
 * @param index - World that's under attack.
 * @param attacker - Owner of the fleet.
 * @param delay - Time per round, 0 fights without showing it.
 * @return - Returns number of rounds.
 */
static unsigned fight(unsigned char index, unsigned char attacker, unsigned delay) {
    unsigned rounds = 0;
    unsigned shipsLost;
    unsigned char defender = galaxy[index].owner;
    unsigned char deciderValue = galaxy[index].special == FORTRESS ? 59 : 49;

    while (attackerShips > 0 && defenderShips > 0) {
        // Set lost ships dynamically with the number of ships left.
        shipsLost = attackerShips < defenderShips ? attackerShips : defenderShips;
        shipsLost = shipsLost > 31 ? shipsLost / 8 : 3;

        // Calculate who loses one round.
        if (rand() % 100 < deciderValue) {
            attackerShips = shipsLost > attackerShips ? 0 : attackerShips - shipsLost;
        } else {
            defenderShips = shipsLost > defenderShips ? 0 : defenderShips - shipsLost;
        }

        // Slowly change decider value so that attacker loses more.
        if (deciderValue < 74) {
            deciderValue++;
        }
        rounds++;

        // Update current battle state.
        if (delay > 0) {
            printFight(attacker, defender);
            playSound(SOUND_SHOT);
            placeChar(galaxy[index].x, galaxy[index].y, (rounds & 1) ? CHAR_EXPLOSION : CHAR_WORLD + index,
                      (rounds & 1) ? COLOR_YELLOW : playerColors[visibleOwner(index)]);
            if (pause(delay)) {
                delay = 0;
            }
        }
    }
    return rounds;
}

/**
 * Simulates attack on a planet and updates the galaxy.
 *
 * <p>Fights without players are not shown.
 *
 * @param index - World that's under attack.
 * @param attacker - Owner of the fleet, 0 for a pirate raid.
 * @param numShips - Number of ships the attacker is attacking with.
 */
void simulateFight(unsigned char index, unsigned char attacker, unsigned numShips) {
    world *target = &galaxy[index];
    unsigned char defender = target->owner;
    unsigned startShips = target->ships;
    unsigned seed, rounds, duration;
    unsigned char wasKnown = target->known;

    attackerShips = numShips;
    defenderShips = startShips;
    if (!IS_HUMAN(attacker) && !IS_HUMAN(defender)) {
        fight(index, attacker, 0);
    } else {
        // Attack message.
        showWorldMessage("Attack on world: ", index, "", SOUND_ALERT);
        if (IS_WARLORD(defender) && !wasKnown) {
            target->known = 1;
            updateMap();
            showMessage("This world belongs", "to the warlord", playerNames[defender], SOUND_REVEAL);
        }
        showText("Attacker: ", "Defender: ", "");
        textcolor(playerColors[attacker]);
        cputsxy(TEXT_X + 10, TEXT_Y, playerNames[attacker]);
        textcolor(playerColors[defender]);
        cputsxy(TEXT_X + 10, TEXT_Y + 1, playerNames[defender]);
        textcolor(textColor);
        pause(90);

        // Fight in advance to spread the rounds over a duration that fits the number of ships.
        clearTextIOField();
        printFight(attacker, defender);
        pause(45);
        seed = rand();
        srand(seed);
        rounds = fight(index, attacker, 0);
        attackerShips = numShips;
        defenderShips = startShips;
        duration = (numShips > 200 ? 200 : numShips) + (startShips > 200 ? 200 : startShips);
        duration = duration * 5 / 2;
        if (duration < 60) {
            duration = 60;
        }
        srand(seed);
        fight(index, attacker, rounds ? duration / rounds + 1 : 0);
        playSound(SOUND_EXPLOSION);

        // End message.
        clearTextIOField();
        gotoxy(TEXT_X, TEXT_Y);
        textcolor(playerColors[attackerShips ? attacker : defender]);
        cprintf("%s won!", playerNames[attackerShips ? attacker : defender]);
        textcolor(textColor);
        gotoxy(TEXT_X, TEXT_Y + 1);
        cprintf("Lost %u vs %u", numShips - attackerShips, startShips - defenderShips);
        gotoxy(TEXT_X, TEXT_Y + 2);
        cprintf("%u ships left", attackerShips ? attackerShips : defenderShips);
        pause(240);
        clearTextIOField();
    }

    // Check if attacker won.
    if (attackerShips > 0) {
        target->owner = attacker;
        target->ships = attackerShips;
        formerOwner[index] = 0;
        target->known = IS_WARLORD(attacker) && (IS_HUMAN(defender) || wasKnown);
    } else {
        target->ships = defenderShips;
    }
}

/**
* Asks for acceptance of map.
 *
 * <p>A number selects another galaxy shape.
 *
 * @return - Returns 0 for not accepting and 1 for acceptance.
*/
unsigned char mapAcceptance() {
    char input;
    char answer = 0;

    showText("Would you like a", "different map?", "1-5: other shape");
    showCursor(1);
    do {
        gotoxy(TEXT_X + (answer ? 16 : 15), TEXT_Y + 1);
        input = getKey();
        playSound(SOUND_KEY);
        if (input == 'y' || input == 'n') {
            cputcxy(TEXT_X + 15, TEXT_Y + 1, input);
            answer = input;
        } else if (input == CH_DEL) {
            cputcxy(TEXT_X + 15, TEXT_Y + 1, ' ');
            answer = 0;
        } else if (input >= '1' && input <= '5') {
            galaxyShape = input - '0';
            answer = 'y';
            break;
        }
    } while (input != CH_ENTER || !answer);
    showCursor(0);
    clearTextIOField();
    return answer == 'n';
}
