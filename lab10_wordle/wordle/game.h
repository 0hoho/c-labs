#ifndef GAME_H
#define GAME_H

#include "guess.h"
#include "words.h"

#define MAX_ATTEMPTS 6   // сколько попыток даётся на слово

enum GameState {
    GAME_PLAYING,
    GAME_WON,
    GAME_LOST
};

// Чем кончилась попытка ввести догадку
enum GuessError {
    GUESS_OK,            // догадка принята и потрачена попытка
    GUESS_BAD_FORMAT,    // не WORD_LEN русских букв
    GUESS_NOT_IN_DICT,   // такого слова нет в словаре
    GUESS_GAME_OVER      // партия уже закончилась
};

// Одна партия
struct Game {
    struct Word secret;                          // загаданное слово
    struct GuessResult attempts[MAX_ATTEMPTS];   // сделанные попытки
    int attempts_count;                          // сколько попыток сделано
    enum GameState state;
    enum LetterStatus keyboard[ALPHABET_SIZE];   // лучший известный статус каждой буквы
};

// Начинает новую партию с загаданным словом secret.
void game_start(struct Game *game, const struct Word *secret);

// Принимает догадку в виде текста (регистр не важен).
// Неверный ввод попытку не тратит.
enum GuessError game_guess(struct Game *game, const struct Dictionary *dict, const char *text);

// Игрок сдался: партия считается проигранной.
void game_give_up(struct Game *game);

#endif
