#include "guess.h"

void guess_evaluate(const struct Word *secret, const struct Word *guess, struct GuessResult *result) {
    // left[буква] - сколько раз эта буква есть в загаданном слове
    // и ещё не "занята" точным совпадением
    int left[ALPHABET_SIZE] = {0};

    result->word = *guess;

    // Проход 1: точные совпадения. Остальные буквы загаданного слова считаем в left.
    for (int i = 0; i < WORD_LEN; i++) {
        if (guess->letters[i] == secret->letters[i]) {
            result->status[i] = LETTER_CORRECT;
        } else {
            result->status[i] = LETTER_ABSENT;
            left[secret->letters[i]]++;
        }
    }

    // Проход 2: буквы не на своих местах слева направо.
    // Каждая найденная буква "тратит" одну неотгаданную букву из left.
    for (int i = 0; i < WORD_LEN; i++) {
        if (result->status[i] == LETTER_ABSENT && left[guess->letters[i]] > 0) {
            result->status[i] = LETTER_PRESENT;
            left[guess->letters[i]]--;
        }
    }
}

int guess_is_correct(const struct GuessResult *result) {
    for (int i = 0; i < WORD_LEN; i++) {
        if (result->status[i] != LETTER_CORRECT) {
            return 0;
        }
    }
    return 1;
}
