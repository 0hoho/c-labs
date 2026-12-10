#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io.h"
#include "ui.h"
#include "utf8.h"

#define BOX_WIDTH 38   // ширина рамки внутри, в символах

// Управляющие последовательности ANSI: после "\033[" идут коды цвета, "m" - конец
#define CODE_RESET  "\033[0m"
#define CODE_BOLD   "\033[1m"
#define CODE_TITLE  "\033[1;36m"       // голубой
#define CODE_DIM    "\033[90m"         // тёмно-серый текст
#define CODE_GREEN  "\033[1;97;42m"    // белый на зелёном
#define CODE_YELLOW "\033[1;30;43m"    // чёрный на жёлтом
#define CODE_GRAY   "\033[1;97;100m"   // белый на сером

// Три ряда клавиатуры ЙЦУКЕН без "ё"
static const char *KEY_ROWS[3] = {"йцукенгшщзхъ", "фывапролджэ", "ячсмитьбю"};

static int use_color = 1;

void ui_init(void) {
    const char *no_color = getenv("NO_COLOR");
    use_color = (no_color == NULL || no_color[0] == '\0');
}

// Возвращает код цвета, если цвета включены, иначе пустую строку.
static const char *style(const char *code) {
    return use_color ? code : "";
}

// Сколько символов (а не байт!) в строке UTF-8: считаем байты, кроме продолжающих (10xxxxxx).
static int display_width(const char *s) {
    int width = 0;
    for (; *s != '\0'; s++) {
        if (((unsigned char)*s & 0xC0) != 0x80) {
            width++;
        }
    }
    return width;
}

// ---------- рамки ----------

static void print_repeat(const char *s, int times) {
    for (int i = 0; i < times; i++) {
        printf("%s", s);
    }
}

static void box_edge(const char *left, const char *fill, const char *right) {
    printf("%s%s", style(CODE_TITLE), left);
    print_repeat(fill, BOX_WIDTH);
    printf("%s%s\n", right, style(CODE_RESET));
}

// Строка внутри рамки: по центру или с отступом в 2 пробела слева.
static void box_text(const char *text, int centered) {
    int free_space = BOX_WIDTH - display_width(text);
    int left = centered ? free_space / 2 : 2;
    int right = free_space - left;

    printf("%s║%s", style(CODE_TITLE), style(CODE_RESET));
    printf("%*s%s%*s", left, "", text, right, "");
    printf("%s║%s\n", style(CODE_TITLE), style(CODE_RESET));
}

// ---------- меню ----------

void ui_print_menu(const char *nick) {
    char player_line[64];
    snprintf(player_line, sizeof(player_line), "Игрок: %s", nick != NULL ? nick : "гость (без статистики)");

    printf("\n");
    box_edge("╔", "═", "╗");
    box_text("W O R D L E", 1);
    box_text("угадай слово за 6 попыток", 1);
    box_edge("╠", "═", "╣");
    box_text("1. Играть", 0);
    box_text("2. Таблица рекордов", 0);
    box_text("3. Правила", 0);
    box_text("4. Сменить игрока", 0);
    box_text("5. Выход", 0);
    box_edge("╠", "═", "╣");
    box_text(player_line, 0);
    box_edge("╚", "═", "╝");
}

enum MenuItem ui_read_menu(void) {
    char line[256];

    printf("Ваш выбор (1-5): ");
    fflush(stdout);   // приглашение без '\n' нужно вытолкнуть на экран вручную

    enum ReadStatus status = read_line(stdin, line, sizeof(line));
    if (status == READ_EOF) {
        return MENU_EOF;
    }
    if (status == READ_TOO_LONG) {
        return MENU_INVALID;
    }

    char *end;
    long value = strtol(line, &end, 10);
    while (*end == ' ') {
        end++;   // пробелы после числа не мешают
    }
    // end == line: не нашлось ни одной цифры; *end != '\0': после числа остался мусор ("2abc")
    if (end == line || *end != '\0' || value < MENU_PLAY || value > MENU_EXIT) {
        return MENU_INVALID;
    }
    return (enum MenuItem)value;
}

// ---------- правила ----------

// Рисует одну плитку (3 символа). letter < 0 - пустая плитка.
static void print_tile(int letter, enum LetterStatus status) {
    char text[3] = "";
    if (letter >= 0) {
        utf8_put_letter(letter, text);
    }

    if (use_color) {
        // пустая плитка тусклая, а клавиша с неиспользованной буквой выглядит обычным текстом
        const char *color = letter < 0 ? CODE_DIM : "";
        if (status == LETTER_CORRECT) {
            color = CODE_GREEN;
        } else if (status == LETTER_PRESENT) {
            color = CODE_YELLOW;
        } else if (status == LETTER_ABSENT) {
            color = CODE_GRAY;
        }
        printf("%s %s %s", color, letter >= 0 ? text : "·", CODE_RESET);
    } else {
        // без цвета: [к] - на своём месте, (к) - есть в слове, " к " - нет в слове
        char open = ' ';
        char close = ' ';
        if (status == LETTER_CORRECT) {
            open = '[';
            close = ']';
        } else if (status == LETTER_PRESENT) {
            open = '(';
            close = ')';
        }
        printf("%c%s%c", open, letter >= 0 ? text : ".", close);
    }
}

void ui_print_legend(void) {
    printf("Цвета: ");
    print_tile(10, LETTER_CORRECT);   // к
    printf(" на своём месте   ");
    print_tile(10, LETTER_PRESENT);
    printf(" есть в слове   ");
    print_tile(10, LETTER_ABSENT);
    printf(" нет в слове\n");
}

void ui_print_rules(void) {
    printf("\n");
    box_edge("╔", "═", "╗");
    box_text("ПРАВИЛА", 1);
    box_edge("╚", "═", "╝");
    printf("Компьютер загадал слово из %d букв. У вас %d попыток.\n", WORD_LEN, MAX_ATTEMPTS);
    printf("Вводите слова из словаря. Регистр не важен, буквы «ё» в игре нет.\n\n");
    ui_print_legend();
    printf("\n");
    printf("Если буква повторяется, она подсвечивается не чаще, чем встречается\n");
    printf("в загаданном слове. Ниже сетки показана клавиатура: на ней видно,\n");
    printf("что уже известно про каждую букву.\n\n");
    printf("Неверный ввод (не %d буквы, слова нет в словаре) попытку не тратит.\n", WORD_LEN);
    printf("Введите 0 вместо слова, чтобы сдаться.\n");
}

// ---------- игра ----------

static void print_keyboard(const struct Game *game) {
    for (int row = 0; row < 3; row++) {
        int letters[16];
        int count = utf8_parse_letters(KEY_ROWS[row], letters, 16);

        printf("%*s", 2 + row * 2, "");   // каждый ряд сдвинут правее, как на настоящей клавиатуре
        for (int i = 0; i < count; i++) {
            enum LetterStatus status = game->keyboard[letters[i]];

            if (use_color && status == LETTER_ABSENT) {
                // буквы, которых нет в слове, приглушаем
                char text[3];
                utf8_put_letter(letters[i], text);
                printf("%s %s %s", CODE_DIM, text, CODE_RESET);
            } else if (!use_color && status == LETTER_ABSENT) {
                printf(" . ");
            } else {
                print_tile(letters[i], status);
            }
        }
        printf("\n");
    }
}

void ui_print_game(const struct Game *game) {
    printf("\n%s", style(CODE_BOLD));
    if (game->state == GAME_PLAYING) {
        printf("ПОПЫТКА %d/%d", game->attempts_count + 1, MAX_ATTEMPTS);
        printf("%s   осталось попыток: %d\n\n", style(CODE_RESET), MAX_ATTEMPTS - game->attempts_count);
    } else {
        printf("ИТОГ%s\n\n", style(CODE_RESET));
    }

    for (int row = 0; row < MAX_ATTEMPTS; row++) {
        printf("  ");
        for (int col = 0; col < WORD_LEN; col++) {
            if (row < game->attempts_count) {
                const struct GuessResult *attempt = &game->attempts[row];
                print_tile(attempt->word.letters[col], attempt->status[col]);
            } else {
                print_tile(-1, LETTER_UNKNOWN);
            }
            printf(" ");
        }
        // пустая строка между рядами, чтобы плитки соседних попыток не сливались
        printf(row < MAX_ATTEMPTS - 1 ? "\n\n" : "\n");
    }

    printf("\n");
    print_keyboard(game);
    printf("\n");
}

void ui_print_result(const struct Game *game) {
    char secret[WORD_BYTES];
    word_to_string(&game->secret, secret);

    if (game->state == GAME_WON) {
        printf("%sПобеда!%s Слово «%s» угадано с попытки %d из %d.\n",
               style(CODE_GREEN), style(CODE_RESET), secret, game->attempts_count, MAX_ATTEMPTS);
    } else {
        printf("%sНе угадали.%s Загаданное слово: «%s».\n",
               style(CODE_YELLOW), style(CODE_RESET), secret);
    }
}

// ---------- таблица рекордов ----------

// Выводит text в поле шириной width (по правому краю или по левому)
static void print_cell(const char *text, int width, int align_left) {
    int pad = width - display_width(text);
    if (pad < 0) {
        pad = 0;
    }
    if (align_left) {
        printf("%s%*s", text, pad, "");
    } else {
        printf("%*s%s", pad, "", text);
    }
}

void ui_print_stats(const struct Stats *stats, const struct Player *current) {
    printf("\n");
    box_edge("╔", "═", "╗");
    box_text("ТАБЛИЦА РЕКОРДОВ", 1);
    box_edge("╚", "═", "╝");

    if (stats->count == 0) {
        printf("Пока никто не играл. Сыграйте партию, чтобы попасть в таблицу.\n");
        return;
    }

    struct Player sorted[MAX_PLAYERS];
    int count = stats_sorted(stats, sorted);

    printf("%s", style(CODE_BOLD));
    print_cell("№", 3, 0);
    printf("  ");
    print_cell("НИК", 3, 1);
    print_cell("ИГР", 6, 0);
    print_cell("ПОБЕД", 7, 0);
    print_cell("%", 6, 0);
    print_cell("СЕРИЯ", 7, 0);
    print_cell("РЕКОРД", 8, 0);
    printf("%s\n", style(CODE_RESET));

    for (int i = 0; i < count; i++) {
        const struct Player *p = &sorted[i];
        int is_current = current != NULL && strcmp(p->nick, current->nick) == 0;
        int percent = p->played > 0 ? p->wins * 100 / p->played : 0;
        char cell[16];

        if (is_current) {
            printf("%s", style(CODE_BOLD));
        }
        snprintf(cell, sizeof(cell), "%d", i + 1);
        print_cell(cell, 3, 0);
        printf("  ");
        print_cell(p->nick, 3, 1);
        snprintf(cell, sizeof(cell), "%d", p->played);
        print_cell(cell, 6, 0);
        snprintf(cell, sizeof(cell), "%d", p->wins);
        print_cell(cell, 7, 0);
        snprintf(cell, sizeof(cell), "%d%%", percent);
        print_cell(cell, 6, 0);
        snprintf(cell, sizeof(cell), "%d", p->streak);
        print_cell(cell, 7, 0);
        snprintf(cell, sizeof(cell), "%d", p->best_streak);
        print_cell(cell, 8, 0);
        if (is_current) {
            printf("  <- вы%s", style(CODE_RESET));
        }
        printf("\n");
    }
}
