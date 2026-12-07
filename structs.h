#ifndef STRUCTS_H
#define STRUCTS_H

// Stops this file from being included twice, which would cause a compile error.

// Fixed sizes used across the program.
#define NAME_LENGTH 50
#define TYPE_NAME_LENGTH 20
#define TYPE_EFFECT_COUNT 19
#define SUMMARY_LENGTH 200
#define TEAM_SIZE 6
#define MOVE_COUNT 4
#define BOARD_SIZE 10

// PHYSICAL uses attack and defense, SPECIAL uses spAtk and spDef.
typedef enum {
    PHYSICAL,
    SPECIAL
} MoveCategory;

// One entry of the type chart: how much an attacking type hits a defending type.
typedef struct {
    char atkName[TYPE_NAME_LENGTH];
    char defName[TYPE_NAME_LENGTH];
    double multiplier;
} TypeEffect;

// An element type, with its effect against every type.
typedef struct {
    char name[TYPE_NAME_LENGTH];
    TypeEffect effects[TYPE_EFFECT_COUNT];
} Type;

// One move: its name, type, category, power, and range.
typedef struct {
    char name[NAME_LENGTH];
    Type type;
    MoveCategory category;
    double power;
    int range;
} Move;

// A board cell: x is the column, y is the row.
typedef struct {
    int x;
    int y;
} Position;

// One Pokemon with its stats and four moves.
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

// One player with their name, six-Pokemon team, active team member, and board position.
typedef struct {
    char name[NAME_LENGTH];
    Pokemon Pokemons[TEAM_SIZE];
    int currentIndex;
    Position position;
} Player;

// The record of one round: its number and a text summary.
typedef struct {
    int roundNumber;
    char summary[SUMMARY_LENGTH];
} RoundLog;

#endif
