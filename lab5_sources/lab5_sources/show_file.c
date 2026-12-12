/*
 * show_file.c — вывод содержимого текстового файла на экран.
 * Использование: show_file имя_файла N
 *   N > 0 — выводить группы по N строк, после каждой группы
 *           ожидать нажатия клавиши;
 *   N = 0 — вывести весь файл сплошным текстом.
 * Чтение файла — только fgetc(), вывод — только putc().
 * Контролируются ошибки открытия, чтения, записи и закрытия файла.
 */
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    FILE *f;
    long group;                         /* число строк в группе */
    char *end;
    int c;
    long lines = 0;                     /* строк в текущей группе */

    if (argc != 3) {
        fprintf(stderr, "Использование: %s имя_файла N\n", argv[0]);
        return 1;
    }
    group = strtol(argv[2], &end, 10);  /* разбор аргумента N */
    if (end == argv[2] || *end != '\0' || group < 0) {
        fprintf(stderr, "Неверное значение N: %s\n", argv[2]);
        return 1;
    }
    f = fopen(argv[1], "r");            /* контроль открытия */
    if (f == NULL) {
        perror(argv[1]);
        return 1;
    }
    while ((c = fgetc(f)) != EOF) {
        if (putc(c, stdout) == EOF) {   /* контроль записи */
            perror("putc");
            fclose(f);
            return 1;
        }
        if (c == '\n') {
            lines++;
            if (group > 0 && lines == group) {
                printf("-- для продолжения нажмите Enter --");
                fflush(stdout);
                if (fgetc(stdin) == EOF) {  /* ожидание клавиши */
                    fclose(f);
                    return 1;
                }
                lines = 0;
            }
        }
    }
    if (ferror(f)) {                    /* контроль чтения */
        perror("fgetc");
        fclose(f);
        return 1;
    }
    if (fclose(f) != 0) {               /* контроль закрытия */
        perror("fclose");
        return 1;
    }
    return 0;
}
