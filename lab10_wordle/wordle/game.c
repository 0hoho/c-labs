#include <string.h>
#include "game.h"

void game_start(struct Game *game, const struct Word *secret) {
    // Обнуляем всё сразу: счётчик попыток = 0, state = GAME_PLAYING (0),
    // вся клавиатура = LETTER_UNKNOWN (0).
    memset(game, 0, sizeof(*game));
    game->secret = *secret;
}

enum GuessError game_guess(struct Game *game, const struct Dictionary *dict, const char *text) {
    if (game->state != GAME_PLAYING) {
        return GUESS_GAME_OVER;
    }

    struct Word word;
    if (!word_from_string(text, &word)) {
        return GUESS_BAD_FORMAT;
    }
    if (!dict_contains(dict, &word)) {
        return GUESS_NOT_IN_DICT;
    }

    // Догадка корректна: оцениваем и записываем в следующую свободную попытку.
    struct GuessResult *result = &game->attempts[game->attempts_count];
    guess_evaluate(&game->secret, &word, result);
    game->attempts_count++;

    // Клавиатура помнит лучший статус каждой буквы (CORRECT > PRESENT > ABSENT).
    for (int i = 0; i < WORD_LEN; i++) {
        int letter = word.letters[i];
        if (result->status[i] > game->keyboard[letter]) {
            game->keyboard[letter] = result->status[i];
        }
    }

    if (guess_is_correct(result)) {
        game->state = GAME_WON;
    } else if (game->attempts_count == MAX_ATTEMPTS) {
        game->state = GAME_LOST;
    }
    return GUESS_OK;
}

void game_give_up(struct Game *game) {
    if (game->state == GAME_PLAYING) {
        game->state = GAME_LOST;
    }
}
