#include <stdio.h>
#include <stdlib.h>
#include "structs.h"
#include "functions.h"

// Runs the game: calls playRound until one player has no Pokemon with HP above 0.
// The battle history starts empty (NULL) and grows by one RoundLog element before each round.
void game(Player *player1, Player *player2, RoundLog **history, int *historyCount) {
    *historyCount = 0;
    *history = NULL;
    int roundNumber = 1;
    int player1Alive = 1;
    int player2Alive = 1;

    while (1) {
        // A player is alive if at least one of their six Pokemon has HP above 0.
        player1Alive = 0;
        player2Alive = 0;
        for (int teamIndex = 0; teamIndex < TEAM_SIZE; teamIndex++) {
            if (player1->Pokemons[teamIndex].currentHP > 0) {
                player1Alive = 1;
            }
            if (player2->Pokemons[teamIndex].currentHP > 0) {
                player2Alive = 1;
            }
        }
        if (!player1Alive || !player2Alive) {
            break;
        }

        // Add one element to the history. realloc keeps the old elements and gives the new one.
        RoundLog *newHistory = realloc(*history, (size_t)(*historyCount + 1) * sizeof(RoundLog));
        if (newHistory == NULL) {
            printf("Error: could not allocate memory for the battle history\n");
            free(*history);
            exit(EXIT_FAILURE);
        }
        *history = newHistory;

        // Pass the new element by address, so playRound can fill its summary.
        playRound(player1, player2, roundNumber, &(*history)[*historyCount]);
        (*historyCount)++;
        roundNumber++;
    }

    // Print the winner, then the whole history.
    if (player1Alive) {
        printf("%s wins the battle!\n", player1->name);
    } else {
        printf("%s wins the battle!\n", player2->name);
    }
    printf("Battle history:\n");
    for (int roundIndex = 0; roundIndex < *historyCount; roundIndex++) {
        printf("Round %d: %s\n", (*history)[roundIndex].roundNumber, (*history)[roundIndex].summary);
    }

    // The history is no longer needed, so release it.
    free(*history);
    *history = NULL;
    *historyCount = 0;
}

// Releases the Moves and Pokemons arrays that were allocated in the initialization functions.
// Each array was allocated with one malloc call, so one free call releases each array.
void freeMemory(Move *moves, Pokemon *pokemons) {
    free(moves);
    free(pokemons);
}
