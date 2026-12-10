#ifndef STATS_H
#define STATS_H

#define NICK_LEN 3        // длина ника
#define MAX_PLAYERS 100   // сколько игроков помещается в таблицу

// Статистика одного игрока
struct Player {
    char nick[NICK_LEN + 1];   // ник и '\0'
    int played;                // сыграно партий
    int wins;                  // побед
    int streak;                // текущая серия побед подряд
    int best_streak;           // лучшая серия
};

// Все игроки. Массив фиксированного размера: указатели на игроков остаются верными,
// пока жива структура Stats.
struct Stats {
    struct Player players[MAX_PLAYERS];
    int count;     // сколько игроков в таблице
    int skipped;   // сколько строк файла пропущено при загрузке
};

enum StatsLoad {
    STATS_LOADED,     // файл прочитан (битые строки пропущены, см. skipped)
    STATS_NO_FILE     // файла нет: это не ошибка, статистика просто пустая
};

// Делает таблицу пустой.
void stats_init(struct Stats *stats);

// Читает файл с рекордами. Формат строки: "НИК сыграно побед серия лучшая_серия".
// Пустые строки пропускаются молча, битые - пропускаются и считаются в stats->skipped.
enum StatsLoad stats_load(struct Stats *stats, const char *path);

// Записывает всю таблицу в файл. Возвращает 1 при успехе, 0 при ошибке.
int stats_save(const struct Stats *stats, const char *path);

// Проверяет ник, который ввёл пользователь (ровно NICK_LEN символов A-Z, a-z, 0-9),
// и записывает его в out заглавными буквами. Возвращает 1, если ник подходит.
// В out должно быть место минимум на NICK_LEN + 1 байт.
int nick_normalize(const char *input, char *out);

// Ищет игрока по нику (ник уже в верхнем регистре). Возвращает NULL, если игрока нет.
struct Player *stats_find(struct Stats *stats, const char *nick);

// Добавляет нового игрока с нулевой статистикой. Возвращает NULL, если таблица заполнена.
struct Player *stats_add(struct Stats *stats, const char *nick);

// Учитывает результат партии: сыграно +1, при победе побед +1 и серия растёт,
// при поражении серия обнуляется.
void player_record_result(struct Player *player, int won);

// Копирует игроков в out (место на MAX_PLAYERS элементов) в порядке рейтинга:
// больше побед - выше; при равенстве - меньше сыграно партий; затем по нику.
// Возвращает количество игроков.
int stats_sorted(const struct Stats *stats, struct Player *out);

#endif
