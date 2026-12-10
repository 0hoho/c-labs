#include <string.h>
#include "io.h"

enum ReadStatus read_line(FILE *f, char *buf, int size) {
    if (fgets(buf, size, f) == NULL) {
        buf[0] = '\0';
        return READ_EOF;
    }

    // длина строки до первого '\n' или '\r' (файл мог прийти из Windows)
    size_t len = strcspn(buf, "\r\n");

    // перевода строки нет, а буфер полон: строка не поместилась
    if (buf[len] == '\0' && len == (size_t)size - 1) {
        int ch;
        while ((ch = fgetc(f)) != '\n' && ch != EOF) {
        }
        return READ_TOO_LONG;
    }

    buf[len] = '\0';   // отрезаем перевод строки
    return READ_OK;
}
