// Автоматические проверки модулей (make test). Игра и меню тут не запускаются.
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "guess.h"
#include "stats.h"
#include "utf8.h"
#include "words.h"

static int failures = 0;

// Если условие ложно, печатаем строку с проверкой и считаем ошибку
#define CHECK(cond)                                                    \
    do {                                                               \
        if (!(cond)) {                                                 \
            printf("ОШИБКА %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            failures++;                                                \
        }                                                              \
    } while (0)

// Записывает текст в файл (для проверки чтения файлов)
static void write_file(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    fputs(text, f);
    fclose(f);
}

// Собирает слово из строки, в которой точно 5 русских букв
static struct Word W(const char *text) {
    struct Word word;
    word_from_string(text, &word);
    return word;
}

// Оценивает догадку и сравнивает с ожидаемым "рисунком": C - на месте, P - есть, A - нет
static int evaluate_is(const char *secret, const char *guess, const char *expected) {
    struct Word s = W(secret);
    struct Word g = W(guess);
    struct GuessResult result;
    guess_evaluate(&s, &g, &result);

    for (int i = 0; i < WORD_LEN; i++) {
        char c = result.status[i] == LETTER_CORRECT ? 'C' : result.status[i] == LETTER_PRESENT ? 'P' : 'A';
        if (c != expected[i]) {
            return 0;
        }
    }
    return 1;
}

static void test_utf8(void) {
    int letters[8];

    CHECK(utf8_parse_letters("кошка", letters, 8) == 5);
    CHECK(letters[0] == 10 && letters[1] == 14 && letters[2] == 24 && letters[3] == 10 && letters[4] == 0);

    CHECK(utf8_parse_letters("КОШКА", letters, 8) == 5);   // заглавные - те же буквы
    CHECK(letters[2] == 24);
    CHECK(utf8_parse_letters("абвгдежзийклмнопрстуфхцчшщъыьэюя", letters, 8) == 32);   // считает все буквы
    CHECK(utf8_parse_letters("", letters, 8) == 0);
    CHECK(utf8_parse_letters("ёлка", letters, 8) == -1);    // ё в алфавите нет
    CHECK(utf8_parse_letters("abc", letters, 8) == -1);
    CHECK(utf8_parse_letters("кош1ка", letters, 8) == -1);
    CHECK(utf8_parse_letters("кош ка", letters, 8) == -1);

    // номер -> буква -> номер для всех 32 букв
    for (int letter = 0; letter < ALPHABET_SIZE; letter++) {
        char text[3];
        int back[2];
        utf8_put_letter(letter, text);
        CHECK(utf8_parse_letters(text, back, 2) == 1 && back[0] == letter);
    }
}

static void test_words(void) {
    struct Word word;
    char text[WORD_BYTES];

    CHECK(word_from_string("кошка", &word));
    word_to_string(&word, text);
    CHECK(strcmp(text, "кошка") == 0);

    CHECK(!word_from_string("кош", &word));
    CHECK(!word_from_string("кошкаа", &word));
    CHECK(!word_from_string("кошк1", &word));
    CHECK(!word_from_string("", &word));
}

static void test_guess(void) {
    CHECK(evaluate_is("кошка", "кошка", "CCCCC"));
    CHECK(evaluate_is("кошка", "лампа", "AAAAC"));
    CHECK(evaluate_is("лампа", "ааааа", "ACAAC"));   // обе "а" на местах, остальные не подсвечиваются
    CHECK(evaluate_is("кошка", "ккккк", "CAACA"));
    CHECK(evaluate_is("ветер", "еееее", "ACACA"));
    CHECK(evaluate_is("лампа", "ааала", "ACAPC"));   // лишние "а" не жёлтые, "л" жёлтая
    CHECK(evaluate_is("лампа", "алааа", "PPAAC"));   // "а" слева получила жёлтую, остальные - нет

    struct Word s = W("кошка");
    struct Word g = W("кошка");
    struct GuessResult result;
    guess_evaluate(&s, &g, &result);
    CHECK(guess_is_correct(&result));
    g = W("лампа");
    guess_evaluate(&s, &g, &result);
    CHECK(!guess_is_correct(&result));
}

static void test_game(void) {
    struct Dictionary dict;
    struct Game game;

    write_file("test_words.tmp", "кошка\nлампа\nветка\nвилка\n");
    CHECK(dict_load(&dict, "test_words.tmp") == LOAD_OK);
    CHECK(dict.count == 4);

    // неверный ввод попытку не тратит
    struct Word secret = W("кошка");
    game_start(&game, &secret);
    CHECK(game_guess(&game, &dict, "кош") == GUESS_BAD_FORMAT);
    CHECK(game_guess(&game, &dict, "абвгд") == GUESS_NOT_IN_DICT);
    CHECK(game_guess(&game, &dict, "") == GUESS_BAD_FORMAT);
    CHECK(game.attempts_count == 0);
    CHECK(game.state == GAME_PLAYING);

    // клавиатура помнит лучший статус буквы
    CHECK(game_guess(&game, &dict, "ЛАМПА") == GUESS_OK);   // регистр не важен
    CHECK(game.attempts_count == 1);
    CHECK(game.keyboard[11] == LETTER_ABSENT);    // л
    CHECK(game.keyboard[0] == LETTER_CORRECT);    // а
    CHECK(game.keyboard[10] == LETTER_UNKNOWN);   // к ещё не использовалась

    // победа
    CHECK(game_guess(&game, &dict, "кошка") == GUESS_OK);
    CHECK(game.state == GAME_WON);
    CHECK(game_guess(&game, &dict, "лампа") == GUESS_GAME_OVER);
    CHECK(game.attempts_count == 2);

    // поражение после MAX_ATTEMPTS неверных попыток
    game_start(&game, &secret);
    for (int i = 0; i < MAX_ATTEMPTS; i++) {
        CHECK(game.state == GAME_PLAYING);
        CHECK(game_guess(&game, &dict, "ветка") == GUESS_OK);
    }
    CHECK(game.state == GAME_LOST);
    CHECK(game.attempts_count == MAX_ATTEMPTS);

    // сдаться
    game_start(&game, &secret);
    game_give_up(&game);
    CHECK(game.state == GAME_LOST);

    // победа с последней попытки - это победа
    game_start(&game, &secret);
    for (int i = 0; i < MAX_ATTEMPTS - 1; i++) {
        game_guess(&game, &dict, "ветка");
    }
    CHECK(game_guess(&game, &dict, "кошка") == GUESS_OK);
    CHECK(game.state == GAME_WON);

    dict_free(&dict);
    remove("test_words.tmp");
}

static void test_dictionary_file(void) {
    struct Dictionary dict;

    CHECK(dict_load(&dict, "test_net_takogo_faila.tmp") == LOAD_NO_FILE);

    write_file("test_words.tmp", "");
    CHECK(dict_load(&dict, "test_words.tmp") == LOAD_NO_WORDS);

    write_file("test_words.tmp", "hello\nкот\nшестеро\n123\nёлка\n");
    CHECK(dict_load(&dict, "test_words.tmp") == LOAD_NO_WORDS);

    // CRLF, дубли, регистр, пустые строки, нет '\n' в конце
    write_file("test_words.tmp", "кошка\r\nКОШКА\r\n\r\nvilka\r\nвилка\r\nлампа");
    CHECK(dict_load(&dict, "test_words.tmp") == LOAD_OK);
    CHECK(dict.count == 3);
    CHECK(dict.skipped == 2);
    dict_free(&dict);

    remove("test_words.tmp");
}

static void test_nicks_and_players(void) {
    char nick[NICK_LEN + 1];

    CHECK(nick_normalize("abc", nick) && strcmp(nick, "ABC") == 0);
    CHECK(nick_normalize("A1b", nick) && strcmp(nick, "A1B") == 0);
    CHECK(nick_normalize("007", nick) && strcmp(nick, "007") == 0);
    CHECK(!nick_normalize("ab", nick));
    CHECK(!nick_normalize("abcd", nick));
    CHECK(!nick_normalize("", nick));
    CHECK(!nick_normalize("a-c", nick));
    CHECK(!nick_normalize("a c", nick));
    CHECK(!nick_normalize("абв", nick));   // кириллица не подходит

    struct Player p = {"ABC", 0, 0, 0, 0};
    player_record_result(&p, 1);
    player_record_result(&p, 1);
    player_record_result(&p, 0);
    player_record_result(&p, 1);
    CHECK(p.played == 4 && p.wins == 3 && p.streak == 1 && p.best_streak == 2);
}

static void test_stats_file(void) {
    struct Stats stats;

    CHECK(stats_load(&stats, "test_net_takogo_faila.tmp") == STATS_NO_FILE);
    CHECK(stats.count == 0);

    write_file("test_scores.tmp", "");
    CHECK(stats_load(&stats, "test_scores.tmp") == STATS_LOADED);
    CHECK(stats.count == 0 && stats.skipped == 0);

    write_file("test_scores.tmp",
               "AAA 10 6 2 4\n"      // нормальная строка
               "\n"                  // пустая: пропускается без предупреждения
               "BBB 5 5 5 5\r\n"     // CRLF
               "CCC два 1 1 1\n"     // буквы вместо чисел
               "DDD 5 3 1\n"         // мало полей
               "EEE 5 3 1 2 77\n"    // лишнее поле
               "FFF 3 5 1 1\n"       // побед больше, чем игр
               "GGG 5 3 2 1\n"       // серия больше лучшей серии
               "HHH -1 0 0 0\n"      // отрицательное число
               "ab 1 1 1 1\n"        // короткий ник
               "abcd 1 1 1 1\n"      // длинный ник
               "abc 1 1 1 1\n"       // ник не в верхнем регистре
               "AAA 1 1 1 1\n"       // повтор ника
               "III 1 1 1 1x\n"      // мусор в конце строки
               "JJJ 99999999999 1 1 1\n"   // слишком большое число
               "KKK 2 1 0 1");       // нет '\n' в конце: это нормальная строка
    CHECK(stats_load(&stats, "test_scores.tmp") == STATS_LOADED);
    CHECK(stats.count == 3);
    CHECK(stats.skipped == 12);
    CHECK(stats_find(&stats, "AAA") != NULL && stats_find(&stats, "AAA")->wins == 6);
    CHECK(stats_find(&stats, "BBB") != NULL);
    CHECK(stats_find(&stats, "KKK") != NULL);
    CHECK(stats_find(&stats, "CCC") == NULL);

    // сохранить и прочитать обратно
    struct Player *p = stats_add(&stats, "ZZZ");
    CHECK(p != NULL);
    player_record_result(p, 1);
    CHECK(stats_save(&stats, "test_scores.tmp"));

    struct Stats loaded;
    CHECK(stats_load(&loaded, "test_scores.tmp") == STATS_LOADED);
    CHECK(loaded.count == 4 && loaded.skipped == 0);
    CHECK(stats_find(&loaded, "ZZZ") != NULL && stats_find(&loaded, "ZZZ")->best_streak == 1);

    // порядок в рейтинге: больше побед выше, при равенстве меньше партий
    struct Player sorted[MAX_PLAYERS];
    CHECK(stats_sorted(&loaded, sorted) == 4);
    CHECK(strcmp(sorted[0].nick, "AAA") == 0);   // 6 побед
    CHECK(strcmp(sorted[1].nick, "BBB") == 0);   // 5 побед
    CHECK(strcmp(sorted[2].nick, "ZZZ") == 0);   // 1 победа из 1 партии
    CHECK(strcmp(sorted[3].nick, "KKK") == 0);   // 1 победа из 2 партий

    // таблица заполняется до MAX_PLAYERS
    stats_init(&stats);
    for (int i = 0; i < MAX_PLAYERS; i++) {
        char name[NICK_LEN + 1];
        snprintf(name, sizeof(name), "%03d", i);
        CHECK(stats_add(&stats, name) != NULL);
    }
    CHECK(stats_add(&stats, "ABC") == NULL);

    // нельзя записать в несуществующую папку
    CHECK(!stats_save(&stats, "net_takoi_papki/scores.tmp"));

    remove("test_scores.tmp");
}

int main(void) {
    test_utf8();
    test_words();
    test_guess();
    test_game();
    test_dictionary_file();
    test_nicks_and_players();
    test_stats_file();

    if (failures == 0) {
        printf("Все проверки пройдены.\n");
        return 0;
    }
    printf("Ошибок: %d\n", failures);
    return 1;
}
