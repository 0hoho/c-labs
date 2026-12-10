#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "io.h"
#include "stats.h"
#include "ui.h"
#include "words.h"

#define DICT_FILE "words.txt"
#define SCORES_FILE "scores.txt"

static void print_usage(const char *program) {
    printf("Использование: %s [--seed число]\n", program);
    printf("  --seed  зафиксировать случайность: с одним числом всегда загадывается одно слово\n");
}

// Спрашивает ник. Возвращает 0, если ввод закончился (Ctrl+D), иначе 1.
// В *player записывается выбранный игрок или NULL, если играем гостем.
static int choose_player(struct Stats *stats, struct Player **player) {
    char line[256];

    while (1) {
        printf("\nВведите ник (%d символа: A-Z, 0-9) или нажмите Enter, чтобы играть без статистики: ", NICK_LEN);
        fflush(stdout);

        enum ReadStatus status = read_line(stdin, line, sizeof(line));
        if (status == READ_EOF) {
            return 0;
        }
        if (status == READ_OK && line[0] == '\0') {
            *player = NULL;   // гость
            return 1;
        }

        char nick[NICK_LEN + 1];
        if (status == READ_TOO_LONG || !nick_normalize(line, nick)) {
            printf("Ник должен состоять ровно из %d латинских букв или цифр.\n", NICK_LEN);
            continue;
        }

        struct Player *found = stats_find(stats, nick);
        if (found != NULL) {
            printf("С возвращением, %s! Сыграно партий: %d, побед: %d.\n", nick, found->played, found->wins);
        } else {
            found = stats_add(stats, nick);
            if (found == NULL) {
                printf("Таблица игроков заполнена, играем без статистики.\n");
                *player = NULL;
                return 1;
            }
            printf("Новый игрок %s добавлен.\n", nick);
        }
        *player = found;
        return 1;
    }
}

// Одна партия. player == NULL - гость, его результат не записывается.
static void play_round(const struct Dictionary *dict, struct Stats *stats, struct Player *player) {
    struct Game game;
    char line[256];

    game_start(&game, dict_random(dict));
    printf("\nЯ загадал слово из %d букв.\n", WORD_LEN);
    ui_print_legend();

    while (game.state == GAME_PLAYING) {
        ui_print_game(&game);
        printf("Ваша догадка (0 - сдаться): ");
        fflush(stdout);

        enum ReadStatus status = read_line(stdin, line, sizeof(line));
        if (status == READ_EOF) {
            return;   // ввод закончился: партию бросаем без записи результата
        }
        if (status == READ_TOO_LONG) {
            printf("Нужно ровно %d русских букв.\n", WORD_LEN);
            continue;
        }
        if (strcmp(line, "0") == 0) {
            game_give_up(&game);
            break;
        }

        switch (game_guess(&game, dict, line)) {
            case GUESS_OK:
                break;
            case GUESS_BAD_FORMAT:
                printf("Нужно ровно %d русских букв (без «ё»).\n", WORD_LEN);
                break;
            case GUESS_NOT_IN_DICT:
                printf("Такого слова нет в словаре.\n");
                break;
            case GUESS_GAME_OVER:
                break;
        }
    }

    ui_print_game(&game);
    ui_print_result(&game);

    if (player != NULL) {
        player_record_result(player, game.state == GAME_WON);
        if (stats_save(stats, SCORES_FILE)) {
            printf("%s: побед %d из %d, серия %d, лучшая серия %d.\n",
                   player->nick, player->wins, player->played, player->streak, player->best_streak);
        } else {
            printf("Не удалось сохранить статистику в файл %s.\n", SCORES_FILE);
        }
    }
}

int main(int argc, char *argv[]) {
    unsigned int seed = (unsigned int)time(NULL);

    // Необязательный параметр --seed число
    if (argc == 3 && strcmp(argv[1], "--seed") == 0) {
        char *end;
        long value = strtol(argv[2], &end, 10);
        if (end == argv[2] || *end != '\0' || value < 0) {
            print_usage(argv[0]);
            return 1;
        }
        seed = (unsigned int)value;
    } else if (argc != 1) {
        print_usage(argv[0]);
        return 1;
    }

    ui_init();

    // 1. Словарь: без него играть нельзя
    struct Dictionary dict;
    switch (dict_load(&dict, DICT_FILE)) {
        case LOAD_OK:
            break;
        case LOAD_NO_FILE:
            printf("Не удалось открыть файл %s. Запускайте игру из папки с этим файлом.\n", DICT_FILE);
            return 1;
        case LOAD_NO_WORDS:
            printf("В файле %s нет ни одного слова из %d русских букв.\n", DICT_FILE, WORD_LEN);
            return 1;
        case LOAD_NO_MEMORY:
            printf("Не хватило памяти для словаря.\n");
            return 1;
    }
    if (dict.skipped > 0) {
        printf("Предупреждение: в %s пропущено строк: %d (не %d русских букв или повтор).\n",
               DICT_FILE, dict.skipped, WORD_LEN);
    }

    // 2. Статистика: нет файла - это нормально, битые строки пропускаются
    struct Stats stats;
    stats_load(&stats, SCORES_FILE);
    if (stats.skipped > 0) {
        printf("Предупреждение: в %s пропущено строк: %d (битые или повторяющиеся).\n",
               SCORES_FILE, stats.skipped);
    }

    srand(seed);

    // 3. Игрок и главное меню
    struct Player *player = NULL;
    int running = choose_player(&stats, &player);

    while (running) {
        ui_print_menu(player != NULL ? player->nick : NULL);

        switch (ui_read_menu()) {
            case MENU_PLAY:
                play_round(&dict, &stats, player);
                break;
            case MENU_STATS:
                ui_print_stats(&stats, player);
                break;
            case MENU_RULES:
                ui_print_rules();
                break;
            case MENU_NICK:
                running = choose_player(&stats, &player);
                break;
            case MENU_INVALID:
                printf("Нет такого пункта меню. Введите число от 1 до 5.\n");
                break;
            case MENU_EXIT:
            case MENU_EOF:
                running = 0;
                break;
        }
    }

    printf("\nДо встречи!\n");
    dict_free(&dict);
    return 0;
}
