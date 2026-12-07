#include <stdio.h>
#include <string.h>
#include "structs.h"
#include "functions.h"

// The farthest a Pokemon may move in one turn, in board cells.
#define MAX_MOVE_DISTANCE 3

// Runs one round: asks both players for their action, then applies the actions in order.
// Fills roundLog with the round number and a short summary of what happened.
void playRound(Player *player1, Player *player2, int roundNumber, RoundLog *roundLog) {
    Player *players[2];
    players[0] = player1;
    players[1] = player2;

    // Show the board before the players choose.
    printBoard(player1, player2);

    // Each player's choices for this round.
    int actions[2];
    int moveChoices[2];
    int switchChoices[2];
    Position targets[2];

    // Ask both players for their choices before anything is applied.
    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
        Player *player = players[playerIndex];
        Player *opponent = players[1 - playerIndex];
        Pokemon *activePokemon = &player->Pokemons[player->currentIndex];

        // Ask for the main action: 1 attack, 2 change Pokemon, or 3 move.
        int chosenAction = 0;
        while (chosenAction < 1 || chosenAction > 3) {
            printf("\n%s, choose an action:\n", player->name);
            printf("1 - Attack\n2 - Change Pokemon\n3 - Move\n");
            printf("Your choice: ");
            if (scanf("%d", &chosenAction) != 1) {
                // The input was not a number. Discard the rest of the line and ask again.
                chosenAction = 0;
                int leftover;
                while ((leftover = getchar()) != '\n' && leftover != EOF) {
                }
            }
        }
        actions[playerIndex] = chosenAction;

        if (chosenAction == 1) {
            // Attack: list the active Pokemon's moves with their ranges, then ask for one.
            int chosenMove = 0;
            int isValid = 0;
            while (!isValid) {
                printf("Choose a move:\n");
                for (int moveIndex = 0; moveIndex < MOVE_COUNT; moveIndex++) {
                    printf("%d - %s (range %d)\n", moveIndex + 1,
                           activePokemon->moves[moveIndex].name, activePokemon->moves[moveIndex].range);
                }
                printf("Please select a move: ");
                if (scanf("%d", &chosenMove) != 1) {
                    chosenMove = 0;
                    int leftover;
                    while ((leftover = getchar()) != '\n' && leftover != EOF) {
                    }
                }
                isValid = chosenMove >= 1 && chosenMove <= MOVE_COUNT;
                if (!isValid) {
                    printf("That is not a move number. Try again.\n");
                }
            }
            // Store the move as a 0-based index into the moves array.
            moveChoices[playerIndex] = chosenMove - 1;
        } else if (chosenAction == 2) {
            // Change Pokemon: list the team members that still have HP, then ask for one.
            int chosenTeamMember = 0;
            int isValid = 0;
            while (!isValid) {
                printf("Choose a Pokemon to switch with:\n");
                for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
                    if (player->Pokemons[teamIndex].currentHP > 0) {
                        printf("%d - %s\n", teamIndex + 1, player->Pokemons[teamIndex].name);
                    }
                }
                printf("Please select a Pokemon to switch: ");
                if (scanf("%d", &chosenTeamMember) != 1) {
                    chosenTeamMember = 0;
                    int leftover;
                    while ((leftover = getchar()) != '\n' && leftover != EOF) {
                    }
                }
                // The number must be from 1 to 6, and that Pokemon must still have HP.
                isValid = chosenTeamMember >= 1 && chosenTeamMember <= TEAM_SIZE &&
                          player->Pokemons[chosenTeamMember - 1].currentHP > 0;
                if (!isValid) {
                    printf("That Pokemon cannot be chosen. Try again.\n");
                }
            }
            // Store the team position as a 0-based index.
            switchChoices[playerIndex] = chosenTeamMember - 1;
        } else {
            // Move: ask for the target cell, then check that it is a legal place to go.
            Position target;
            int isValid = 0;
            while (!isValid) {
                printf("Please enter target x and y: ");
                int targetX = -1;
                int targetY = -1;
                if (scanf("%d %d", &targetX, &targetY) != 2) {
                    int leftover;
                    while ((leftover = getchar()) != '\n' && leftover != EOF) {
                    }
                }
                target.x = targetX;
                target.y = targetY;

                // The cell must be on the board, must not be the opponent's cell, and must be 1 to 3 cells away.
                int insideBoard = targetX >= 0 && targetX < BOARD_SIZE && targetY >= 0 && targetY < BOARD_SIZE;
                int isOpponentCell = insideBoard && targetX == opponent->position.x && targetY == opponent->position.y;
                int distance = 0;
                if (insideBoard) {
                    distance = calculateDistance(player->position, target);
                }
                isValid = insideBoard && !isOpponentCell && distance >= 1 && distance <= MAX_MOVE_DISTANCE;
                if (!isValid) {
                    printf("Invalid target. Try again.\n");
                }
            }
            targets[playerIndex] = target;
        }
    }

    // Start the summary empty, then add one sentence for each event.
    roundLog->summary[0] = '\0';

    // Step 1: switches are applied first. The new Pokemon stays where the player stands.
    for (int playerIndex = 0; playerIndex < 2; playerIndex++) {
        if (actions[playerIndex] != 2) {
            continue;
        }
        Player *player = players[playerIndex];
        player->currentIndex = switchChoices[playerIndex];

        char eventText[120];
        snprintf(eventText, sizeof(eventText), "%s switched to %s. ",
                 player->name, player->Pokemons[player->currentIndex].name);
        strncat(roundLog->summary, eventText, SUMMARY_LENGTH - strlen(roundLog->summary) - 1);
        printf("%s\n", eventText);
    }

    // Work out which player acts first in the movement and attack steps. The faster Pokemon goes first.
    // On a tie, player 1 goes first.
    int order[2];
    Pokemon *firstActive = &player1->Pokemons[player1->currentIndex];
    Pokemon *secondActive = &player2->Pokemons[player2->currentIndex];
    if (secondActive->speed > firstActive->speed) {
        order[0] = 1;
        order[1] = 0;
    } else {
        order[0] = 0;
        order[1] = 1;
    }

    // Step 2: movement. A move is cancelled if the opponent is standing on the target cell by then.
    for (int orderIndex = 0; orderIndex < 2; orderIndex++) {
        int playerIndex = order[orderIndex];
        if (actions[playerIndex] != 3) {
            continue;
        }
        Player *player = players[playerIndex];
        Player *opponent = players[1 - playerIndex];
        Position target = targets[playerIndex];

        char eventText[120];
        if (target.x == opponent->position.x && target.y == opponent->position.y) {
            snprintf(eventText, sizeof(eventText), "%s's move was blocked. ", player->name);
        } else {
            player->position = target;
            snprintf(eventText, sizeof(eventText), "%s moved to (%d,%d). ",
                     player->name, target.x, target.y);
        }
        strncat(roundLog->summary, eventText, SUMMARY_LENGTH - strlen(roundLog->summary) - 1);
        printf("%s\n", eventText);
    }

    // Step 3: attacks, in the same speed order.
    // pokemonFainted[i] is 1 if player i's Pokemon fainted this round, so that player cannot attack.
    int pokemonFainted[2] = {0, 0};
    for (int orderIndex = 0; orderIndex < 2; orderIndex++) {
        int playerIndex = order[orderIndex];
        if (actions[playerIndex] != 1 || pokemonFainted[playerIndex]) {
            continue;
        }
        Player *player = players[playerIndex];
        Player *opponent = players[1 - playerIndex];
        Pokemon *attacker = &player->Pokemons[player->currentIndex];
        Pokemon *defender = &opponent->Pokemons[opponent->currentIndex];
        Move *move = &attacker->moves[moveChoices[playerIndex]];

        int distance = calculateDistance(player->position, opponent->position);
        int damage = applyDamage(attacker, defender, move, distance);

        char eventText[120];
        if (distance > move->range) {
            snprintf(eventText, sizeof(eventText), "%s's %s missed. ", attacker->name, move->name);
        } else {
            snprintf(eventText, sizeof(eventText), "%s used %s for %d damage. ",
                     attacker->name, move->name, damage);
        }
        strncat(roundLog->summary, eventText, SUMMARY_LENGTH - strlen(roundLog->summary) - 1);

        // If the defender fainted, its owner cannot attack this round,
        // and the owner's next Pokemon with HP above 0 takes over.
        if (defender->currentHP <= 0) {
            pokemonFainted[1 - playerIndex] = 1;

            snprintf(eventText, sizeof(eventText), "%s fainted. ", defender->name);
            strncat(roundLog->summary, eventText, SUMMARY_LENGTH - strlen(roundLog->summary) - 1);
            printf("%s\n", eventText);

            for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
                if (opponent->Pokemons[teamIndex].currentHP > 0) {
                    opponent->currentIndex = teamIndex;
                    break;
                }
            }
        }
    }

    // Record the round number at the end of the round.
    roundLog->roundNumber = roundNumber;
}
