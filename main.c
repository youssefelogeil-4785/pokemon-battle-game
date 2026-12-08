#include <stdlib.h>
#include "pokemon.h"

int main(void) {
    Type types[ATTACKING_TYPE_COUNT];
    Move *moves = NULL;
    int moveCount = 0;
    Pokemon *pokemons = NULL;
    int pokemonCount = 0;
    Player player1;
    Player player2;
    RoundLog *history = NULL;
    int historyCount = 0;

    int status = initialize(types, &moves, &moveCount, &pokemons, &pokemonCount, &player1, &player2);
    if (status == 0) {  // the game only starts if everything loaded
        status = game(&player1, &player2, &history, &historyCount);
    }

    freeMemory(moves, pokemons);
    return status;
}
