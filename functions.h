#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "structs.h"

// Number of attacking types in types.txt. The None type is added separately.
#define ATTACKING_TYPE_COUNT 18

void initialize(Type types[], Move **moves, int *moveCount,
                Pokemon **pokemons, int *pokemonCount,
                Player *player1, Player *player2);
int calculateDistance(Position first, Position second);
void printBoard(const Player *player1, const Player *player2);
int applyDamage(const Pokemon *attacker, Pokemon *defender, const Move *move, int distance);
void playRound(Player *player1, Player *player2, int roundNumber, RoundLog *roundLog);
void game(Player *player1, Player *player2, RoundLog **history, int *historyCount);
void freeMemory(Move *moves, Pokemon *pokemons);

#endif
