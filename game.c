#include <stdio.h>
#include <stdlib.h>
#include "pokemon.h"

int askNumber(int lowest, int highest) {  // keeps asking until the player types a number in range, or gives -1 if the input ended
    int number;
    while (1) {
        int scanResult = scanf("%d", &number);
        if (scanResult == 1 && number >= lowest && number <= highest) {
            return number;
        }

        char wrongWord[100];
        if (scanResult == EOF || (scanResult == 0 && scanf("%99s", wrongWord) == EOF)) {  // a word that isn't a number gets read and thrown away
            printf("\nInput ended. The game stops here.\n");
            return -1;
        }
        printf("Please enter a number from %d to %d: ", lowest, highest);
    }
}

void addText(char summary[], char text[]) {  // adds text to the end of the summary and stops when the summary is full
    int endIndex = 0;
    while (summary[endIndex] != '\0') {
        endIndex++;
    }
    for (int textIndex = 0; text[textIndex] != '\0' && endIndex < SUMMARY_LENGTH - 1; textIndex++) {
        summary[endIndex] = text[textIndex];
        endIndex++;
    }
    summary[endIndex] = '\0';
}

void addNumber(char summary[], int number) {  // turns the number into digits and adds them to the summary
    char digits[12];
    int digitCount = 0;
    int remainingNumber = number;
    do {  // counts how many digits the number has
        digitCount++;
        remainingNumber = remainingNumber / 10;
    } while (remainingNumber > 0);

    digits[digitCount] = '\0';
    for (int digitIndex = digitCount - 1; digitIndex >= 0; digitIndex--) {  // the last digit comes out first, so the digits are filled in from the back
        digits[digitIndex] = '0' + number % 10;
        number = number / 10;
    }
    addText(summary, digits);
}

int playRound(Player *player1, Player *player2, int roundNumber, RoundLog *roundLog) {  // plays one round and writes it into roundLog, or gives 1 if the input ended
    Player *players[2] = {player1, player2};
    int chosenActions[2];
    int chosenMoves[2];
    Position targets[2];

    roundLog->roundNumber = roundNumber;
    roundLog->summary[0] = '\0';
    printBoard(player1, player2);

    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {  // both players pick an action first
        printf("\n%s, choose an action:\n1 - Attack\n2 - Change Pokemon\n3 - Move\nYour choice: ",
               players[playerIndex]->name);
        chosenActions[playerIndex] = askNumber(1, 3);
        if (chosenActions[playerIndex] == -1) {
            return 1;
        }
    }

    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {  // then each player says which move, Pokemon or cell they want
        Player *player = players[playerIndex];
        Player *opponent = players[1 - playerIndex];
        Pokemon *activePokemon = &player->Pokemons[player->currentIndex];
        printf("\n%s:\n", player->name);

        if (chosenActions[playerIndex] == 1) {  // attack
            for (int moveIndex = 0; moveIndex < MOVE_COUNT; moveIndex++) {
                printf("%d - %s (range %d)\n", moveIndex + 1,
                       activePokemon->moves[moveIndex].name, activePokemon->moves[moveIndex].range);
            }
            printf("Please select a move: ");
            int moveNumber = askNumber(1, MOVE_COUNT);
            if (moveNumber == -1) {
                return 1;
            }
            chosenMoves[playerIndex] = moveNumber - 1;
        } else if (chosenActions[playerIndex] == 2) {  // change Pokemon, only the ones with HP left are listed
            for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
                if (player->Pokemons[teamIndex].currentHP > 0) {
                    printf("%d - %s\n", teamIndex + 1, player->Pokemons[teamIndex].name);
                }
            }
            printf("Please select a Pokemon to switch: ");
            int pokemonNumber = askNumber(1, TEAM_SIZE);
            while (pokemonNumber != -1 && player->Pokemons[pokemonNumber - 1].currentHP <= 0) {
                printf("That Pokemon has fainted, choose another one: ");
                pokemonNumber = askNumber(1, TEAM_SIZE);
            }
            if (pokemonNumber == -1) {
                return 1;
            }

            player->currentIndex = pokemonNumber - 1;  // switches always happen first, so it's applied right away
            addText(roundLog->summary, player->name);
            addText(roundLog->summary, " switched to ");
            addText(roundLog->summary, player->Pokemons[pokemonNumber - 1].name);
            addText(roundLog->summary, ". ");
        } else {  // move, the cell has to be 1 to 3 steps away and not the opponent's cell
            int validTarget = 0;
            while (!validTarget) {
                printf("Please enter target x and y: ");
                targets[playerIndex].x = askNumber(0, BOARD_SIZE - 1);
                if (targets[playerIndex].x == -1) {
                    return 1;
                }
                targets[playerIndex].y = askNumber(0, BOARD_SIZE - 1);
                if (targets[playerIndex].y == -1) {
                    return 1;
                }

                int distance = calculateDistance(player->position, targets[playerIndex]);
                int isOpponentCell = targets[playerIndex].x == opponent->position.x &&
                                     targets[playerIndex].y == opponent->position.y;
                validTarget = distance >= 1 && distance <= MAX_MOVE_DISTANCE && !isOpponentCell;
                if (!validTarget) {
                    printf("You can't move there.\n");
                }
            }
        }
    }

    Pokemon *activePokemons[2] = {&player1->Pokemons[player1->currentIndex],
                                  &player2->Pokemons[player2->currentIndex]};
    int firstPlayerIndex = 0;  // the faster Pokemon goes first, and player 1 goes first on a tie
    if (activePokemons[1]->speed > activePokemons[0]->speed) {
        firstPlayerIndex = 1;
    }

    for (int turn = 0; turn < 2; turn++) {  // movement, a move gets blocked if the opponent is already on that cell
        int playerIndex = (firstPlayerIndex + turn) % 2;
        if (chosenActions[playerIndex] != 3) {
            continue;
        }

        Player *player = players[playerIndex];
        Player *opponent = players[1 - playerIndex];
        addText(roundLog->summary, player->name);
        if (targets[playerIndex].x == opponent->position.x && targets[playerIndex].y == opponent->position.y) {
            addText(roundLog->summary, "'s move was blocked. ");
        } else {
            player->position = targets[playerIndex];
            addText(roundLog->summary, " moved to (");
            addNumber(roundLog->summary, targets[playerIndex].x);
            addText(roundLog->summary, ",");
            addNumber(roundLog->summary, targets[playerIndex].y);
            addText(roundLog->summary, "). ");
        }
    }

    for (int turn = 0; turn < 2; turn++) {  // attacks, a Pokemon that fainted earlier this round can't attack
        int playerIndex = (firstPlayerIndex + turn) % 2;
        Pokemon *attacker = activePokemons[playerIndex];
        if (chosenActions[playerIndex] != 1 || attacker->currentHP <= 0) {
            continue;
        }

        Player *opponent = players[1 - playerIndex];
        Pokemon *defender = activePokemons[1 - playerIndex];
        Move *move = &attacker->moves[chosenMoves[playerIndex]];
        int distance = calculateDistance(players[playerIndex]->position, opponent->position);
        int damage = applyDamage(attacker, defender, move, distance);

        addText(roundLog->summary, attacker->name);
        if (damage == -1) {
            addText(roundLog->summary, "'s ");
            addText(roundLog->summary, move->name);
            addText(roundLog->summary, " missed. ");
        } else {
            addText(roundLog->summary, " used ");
            addText(roundLog->summary, move->name);
            addText(roundLog->summary, " (");
            addNumber(roundLog->summary, damage);
            addText(roundLog->summary, " damage). ");
        }

        if (defender->currentHP <= 0) {  // a fainted Pokemon gets replaced by the first one that still has HP
            addText(roundLog->summary, defender->name);
            addText(roundLog->summary, " fainted. ");
            for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
                if (opponent->Pokemons[teamIndex].currentHP > 0) {
                    opponent->currentIndex = teamIndex;
                    break;
                }
            }
        }
    }

    printf("\n%s\n", roundLog->summary);
    return 0;
}

int hasPokemonLeft(Player *player) {  // gives 1 if the player still has a Pokemon with HP left
    for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
        if (player->Pokemons[teamIndex].currentHP > 0) {
            return 1;
        }
    }
    return 0;
}

int game(Player *player1, Player *player2, RoundLog **history, int *historyCount) {  // plays rounds until someone runs out of Pokemon, or gives 1 if something went wrong
    *history = NULL;
    *historyCount = 0;

    while (hasPokemonLeft(player1) && hasPokemonLeft(player2)) {
        RoundLog *biggerHistory = realloc(*history, (*historyCount + 1) * sizeof(RoundLog));  // makes room for one more round
        if (biggerHistory == NULL) {
            printf("Error: not enough memory for the battle history\n");
            free(*history);
            return 1;
        }
        *history = biggerHistory;

        if (playRound(player1, player2, *historyCount + 1, &(*history)[*historyCount]) != 0) {
            free(*history);
            return 1;
        }
        (*historyCount)++;
    }

    Player *winner = hasPokemonLeft(player1) ? player1 : player2;
    printf("\n%s wins the battle!\n", winner->name);

    printf("Battle history:\n");
    for (int roundIndex = 0; roundIndex < *historyCount; roundIndex++) {
        printf("Round %d: %s\n", (*history)[roundIndex].roundNumber, (*history)[roundIndex].summary);
    }
    free(*history);
    return 0;
}

void freeMemory(Move *moves, Pokemon *pokemons) {  // free(NULL) does nothing, so this is safe even if loading stopped early
    free(moves);
    free(pokemons);
}
