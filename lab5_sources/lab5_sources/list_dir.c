/*
 * list_dir.c — вывод на экран содержимого текущего каталога
 * и каталога, заданного первым аргументом командной строки.
 * Контролируются ошибки открытия, чтения и закрытия каталогов.
 */
#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>

/* Вывод содержимого одного каталога; 0 — успех, -1 — ошибка */
static int print_dir(const char *path)
{
    DIR *d;
    struct dirent *entry;

    d = opendir(path);                  /* контроль открытия */
    if (d == NULL) {
        perror(path);
        return -1;
    }
    printf("Содержимое каталога %s:\n", path);
    for (;;) {
        errno = 0;
        entry = readdir(d);             /* чтение очередной записи */
        if (entry == NULL) {
            if (errno != 0) {           /* контроль чтения */
                perror("readdir");
                closedir(d);
                return -1;
            }
            break;                      /* каталог прочитан полностью */
        }
        printf("  %s\n", entry->d_name);
    }
    if (closedir(d) != 0) {             /* контроль закрытия */
        perror("closedir");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    char cwd[PATH_MAX];
    int rc;

    if (argc != 2) {
        fprintf(stderr, "Использование: %s каталог\n", argv[0]);
        return 1;
    }
    if (getcwd(cwd, sizeof cwd) == NULL) {   /* текущий каталог */
        perror("getcwd");
        return 1;
    }
    rc = print_dir(cwd);                /* текущий каталог */
    printf("\n");
    if (print_dir(argv[1]) != 0)        /* заданный каталог */
        rc = -1;
    return rc == 0 ? 0 : 1;
}
