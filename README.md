# pokemon-battle-game
My final project for Computer Programming III. It's a Pokémon battle game you play in the terminal: two players each get 6 random Pokémon, walk around a 10×10 board and attack each other until one of them has no Pokémon left.

## How to compile
Open a terminal in the project folder and run:
```
gcc -Wall -Werror -Wextra *.c -o project
```

**Why it's called `playRound` and not `round`:** the assignment names this function `round`, but C already has its own `round` function for rounding decimals, so using that name gives this error and the code won't compile:
```
error: conflicting types for built-in function 'round'; expected 'double(double)'
```
That's why I named it `playRound`. It works exactly like the `round` function in the assignment.

## How to run
```
./project
```
The battle starts straight away. Each round you pick an action (attack, change Pokémon or move), and at the end the winner and the whole battle history get printed.
