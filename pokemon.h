#ifndef POKEMON_H
#define POKEMON_H

#define ATTACKING_TYPE_COUNT 18  // types.txt has 18 types, None gets added by the program
#define NAME_LENGTH 50
#define TYPE_NAME_LENGTH 20
#define TYPE_EFFECT_COUNT 19
#define SUMMARY_LENGTH 200
#define TEAM_SIZE 6
#define MOVE_COUNT 4
#define BOARD_SIZE 10
#define MAX_MOVE_DISTANCE 3

typedef enum {  // physical uses attack and defense, special uses spAtk and spDef
    PHYSICAL,
    SPECIAL
} MoveCategory;

typedef struct {  // how much one attacking type hurts one defending type
    char atkName[TYPE_NAME_LENGTH];
    char defName[TYPE_NAME_LENGTH];
    double multiplier;
} TypeEffect;

typedef struct {  // a type with its multiplier against every other type
    char name[TYPE_NAME_LENGTH];
    TypeEffect effects[TYPE_EFFECT_COUNT];
} Type;

typedef struct {
    char name[NAME_LENGTH];
    Type type;
    MoveCategory category;
    double power;
    int range;
} Move;

typedef struct {  // x is the column and y is the row
    int x;
    int y;
} Position;

typedef struct {
    char name[NAME_LENGTH];
    Type types[2];
    int maxHP;
    int currentHP;
    int attack;
    int defense;
    int spAtk;
    int spDef;
    int speed;
    Move moves[MOVE_COUNT];
} Pokemon;

typedef struct {
    char name[NAME_LENGTH];
    Pokemon Pokemons[TEAM_SIZE];
    int currentIndex;
    Position position;
} Player;

typedef struct {  // what happened in one round
    int roundNumber;
    char summary[SUMMARY_LENGTH];
} RoundLog;

int countLines(char fileName[]);
void findType(Type types[], char typeName[], Type *foundType);
int initializeTypes(Type types[]);
int initializeMoves(Move **moves, int *moveCount, Type types[]);
int initializePokemons(Pokemon **pokemons, int *pokemonCount, Type types[], Move allMoves[], int moveCount);
int initialize(Type types[], Move **moves, int *moveCount, Pokemon **pokemons, int *pokemonCount,
               Player *player1, Player *player2);

int calculateDistance(Position firstPosition, Position secondPosition);
void printBoard(Player *player1, Player *player2);
int applyDamage(Pokemon *attacker, Pokemon *defender, Move *move, int distance);

int askNumber(int lowest, int highest);
void addText(char summary[], char text[]);
void addNumber(char summary[], int number);
int playRound(Player *player1, Player *player2, int roundNumber, RoundLog *roundLog);
int hasPokemonLeft(Player *player);
int game(Player *player1, Player *player2, RoundLog **history, int *historyCount);
void freeMemory(Move *moves, Pokemon *pokemons);

#endif
