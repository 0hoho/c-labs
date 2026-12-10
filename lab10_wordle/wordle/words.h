#ifndef WORDS_H
#define WORDS_H

#include "utf8.h"

#define WORD_LEN 5                     // длина загаданного слова в буквах
#define WORD_BYTES (WORD_LEN * 2 + 1)  // буфер под слово в UTF-8 вместе с '\0'

// Слово - это WORD_LEN номеров букв (см. utf8.h)
struct Word {
    int letters[WORD_LEN];
};

// Словарь: динамический массив слов
struct Dictionary {
    struct Word *items;   // массив в куче
    int count;            // сколько слов лежит
    int capacity;         // на сколько слов выделена память
    int skipped;          // сколько строк файла пропущено
};

enum LoadStatus {
    LOAD_OK,
    LOAD_NO_FILE,     // файл не открылся
    LOAD_NO_WORDS,    // файл пустой или в нём нет подходящих слов
    LOAD_NO_MEMORY    // malloc/realloc вернул NULL
};

// Превращает строку в слово. Возвращает 1, если в строке ровно WORD_LEN
// русских букв, иначе 0 (тогда содержимое *out не определено).
int word_from_string(const char *s, struct Word *out);

// Записывает слово в out в виде строки UTF-8. Размер out - минимум WORD_BYTES.
void word_to_string(const struct Word *word, char *out);

// Возвращает 1, если слова одинаковые.
int word_equal(const struct Word *a, const struct Word *b);

// Читает слова из файла. В любом случае оставляет *dict в корректном состоянии:
// при ошибке память уже освобождена, dict_free вызывать всё равно безопасно.
enum LoadStatus dict_load(struct Dictionary *dict, const char *path);

// Освобождает память словаря.
void dict_free(struct Dictionary *dict);

// Возвращает 1, если слово есть в словаре.
int dict_contains(const struct Dictionary *dict, const struct Word *word);

// Возвращает случайное слово или NULL, если словарь пуст.
// Перед первым вызовом в программе нужно вызвать srand().
const struct Word *dict_random(const struct Dictionary *dict);

#endif
