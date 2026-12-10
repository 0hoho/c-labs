#include <stdio.h>
#include <stdlib.h>
#include "io.h"
#include "words.h"

#define START_CAPACITY 64

int word_from_string(const char *s, struct Word *out) {
    int n = utf8_parse_letters(s, out->letters, WORD_LEN);
    return n == WORD_LEN;
}

void word_to_string(const struct Word *word, char *out) {
    for (int i = 0; i < WORD_LEN; i++) {
        utf8_put_letter(word->letters[i], out + i * 2);
    }
    // последняя буква уже поставила '\0' после себя
}

int word_equal(const struct Word *a, const struct Word *b) {
    for (int i = 0; i < WORD_LEN; i++) {
        if (a->letters[i] != b->letters[i]) {
            return 0;
        }
    }
    return 1;
}

int dict_contains(const struct Dictionary *dict, const struct Word *word) {
    for (int i = 0; i < dict->count; i++) {
        if (word_equal(&dict->items[i], word)) {
            return 1;
        }
    }
    return 0;
}

// Добавляет слово в конец массива, при необходимости увеличивая его вдвое.
// Возвращает 1 при успехе и 0, если не хватило памяти.
static int dict_push(struct Dictionary *dict, const struct Word *word) {
    if (dict->count == dict->capacity) {
        int new_capacity = dict->capacity == 0 ? START_CAPACITY : dict->capacity * 2;
        struct Word *tmp = realloc(dict->items, new_capacity * sizeof(*tmp));
        if (tmp == NULL) {
            return 0;   // старый массив остался на месте, его освободит вызывающий
        }
        dict->items = tmp;
        dict->capacity = new_capacity;
    }
    dict->items[dict->count] = *word;
    dict->count++;
    return 1;
}

enum LoadStatus dict_load(struct Dictionary *dict, const char *path) {
    dict->items = NULL;
    dict->count = 0;
    dict->capacity = 0;
    dict->skipped = 0;

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return LOAD_NO_FILE;
    }

    char line[256];
    enum ReadStatus status;
    while ((status = read_line(f, line, sizeof(line))) != READ_EOF) {
        if (status == READ_TOO_LONG) {
            dict->skipped++;
            continue;
        }
        if (line[0] == '\0') {
            continue;       // пустые строки молча пропускаем
        }

        struct Word word;
        // слово не подходит: не русские буквы или не WORD_LEN букв, или уже было в файле
        if (!word_from_string(line, &word) || dict_contains(dict, &word)) {
            dict->skipped++;
            continue;
        }

        if (!dict_push(dict, &word)) {
            fclose(f);
            dict_free(dict);
            return LOAD_NO_MEMORY;
        }
    }
    fclose(f);

    if (dict->count == 0) {
        dict_free(dict);
        return LOAD_NO_WORDS;
    }
    return LOAD_OK;
}

void dict_free(struct Dictionary *dict) {
    free(dict->items);
    dict->items = NULL;
    dict->count = 0;
    dict->capacity = 0;
}

const struct Word *dict_random(const struct Dictionary *dict) {
    if (dict->count == 0) {
        return NULL;
    }
    return &dict->items[rand() % dict->count];
}
