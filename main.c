#include <stdlib.h>
#include <time.h>
#include "structs.h"
#include "functions.h"

int main(void) {
    // Seed the random number generator with the current time, so each run picks different Pokemon.
    srand((unsigned int)time(NULL));

    Type types[ATTACKING_TYPE_COUNT];
    Move *moves = NULL;
    int moveCount = 0;
    Pokemon *pokemons = NULL;
    int pokemonCount = 0;
    Player player1;
    Player player2;
    RoundLog *history = NULL;
    int historyCount = 0;

    initialize(types, &moves, &moveCount, &pokemons, &pokemonCount, &player1, &player2);

    // Start the game. The history is freed inside game.
    game(&player1, &player2, &history, &historyCount);
    // Release the moves and Pokemons arrays. The battle history was already freed inside game.
    freeMemory(moves, pokemons);
    return 0;
}
