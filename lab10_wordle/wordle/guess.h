#ifndef GUESS_H
#define GUESS_H

#include "words.h"

// Статус буквы. Числа идут по возрастанию "полезности" буквы:
// по ним клавиатура запоминает лучший статус каждой буквы.
enum LetterStatus {
    LETTER_UNKNOWN,   // буква ещё не использовалась (нужно только клавиатуре)
    LETTER_ABSENT,    // такой буквы нет в слове (или все такие уже учтены)
    LETTER_PRESENT,   // буква есть в слове, но на другом месте
    LETTER_CORRECT    // буква на своём месте
};

// Результат сравнения одной догадки с загаданным словом
struct GuessResult {
    struct Word word;                    // сама догадка
    enum LetterStatus status[WORD_LEN];  // статус каждой буквы догадки
};

// Сравнивает догадку guess с загаданным словом secret по правилам Wordle
// и записывает результат в *result. Правила для повторяющихся букв:
//  1. Сначала отмечаются все буквы на своих местах.
//  2. Затем остальные буквы догадки слева направо получают "есть в слове",
//     но только пока в загаданном слове остаются такие неотгаданные буквы.
void guess_evaluate(const struct Word *secret, const struct Word *guess, struct GuessResult *result);

// Возвращает 1, если все буквы на своих местах (слово угадано).
int guess_is_correct(const struct GuessResult *result);

#endif
