/*
 * find_dup.c — поиск файлов, совпадающих по содержимому,
 * в двух заданных каталогах и всех их подкаталогах.
 * Индивидуальное задание, вариант 4. Лабораторная работа 5.
 *
 * Использование: find_dup каталог1 каталог2 файл_результата
 *
 * Для каждой пары файлов с одинаковым содержимым (один файл из
 * каталога1, другой из каталога2) на консоль и в файл результата
 * выводятся: имя файла, размер, дата создания, права доступа,
 * номер индексного дескриптора.
 *
 * Оптимальность: файлы разного размера не могут совпадать по
 * содержимому, поэтому содержимое читается и сравнивается блоками
 * по 4 Кбайт только для пар с одинаковыми размерами; атрибуты
 * файлов берутся из stat() без чтения данных.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <limits.h>

#define BUF_SIZE 4096                 /* размер блока сравнения */

/* Сведения об одном файле */
typedef struct {
    char   path[PATH_MAX];            /* путь к файлу */
    off_t  size;                      /* размер, байт */
    time_t ctime;                     /* дата создания (st_ctime) */
    mode_t mode;                      /* права доступа */
    ino_t  ino;                       /* номер индексного дескриптора */
} FileInfo;

/* Динамический список файлов */
typedef struct {
    FileInfo *items;
    size_t    count;
} FileList;

/* Добавление файла в список; 0 — успех, -1 — ошибка */
static int add_file(FileList *list, const char *path, const struct stat *st)
{
    FileInfo *p = realloc(list->items, (list->count + 1) * sizeof *p);

    if (p == NULL) {
        perror("realloc");
        return -1;
    }
    list->items = p;
    strcpy(list->items[list->count].path, path);
    list->items[list->count].size  = st->st_size;
    list->items[list->count].ctime = st->st_ctime;
    list->items[list->count].mode  = st->st_mode;
    list->items[list->count].ino   = st->st_ino;
    list->count++;
    return 0;
}

/* Рекурсивный обход каталога; обычные файлы заносятся в список */
static int walk_dir(const char *dir, FileList *list)
{
    DIR *d = opendir(dir);
    struct dirent *entry;
    char path[PATH_MAX];
    struct stat st;

    if (d == NULL) {                   /* контроль открытия каталога */
        perror(dir);
        return -1;
    }
    for (;;) {
        errno = 0;
        entry = readdir(d);            /* чтение очередной записи */
        if (entry == NULL) {
            if (errno != 0) {          /* контроль чтения каталога */
                perror("readdir");
                closedir(d);
                return -1;
            }
            break;                     /* каталог прочитан полностью */
        }
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;                  /* служебные записи пропускаем */
        if (snprintf(path, sizeof path, "%s/%s", dir, entry->d_name)
                >= (int) sizeof path) {
            fprintf(stderr, "Слишком длинный путь: %s/%s\n",
                    dir, entry->d_name);
            continue;
        }
        if (lstat(path, &st) != 0) {   /* lstat: не следуем по ссылкам */
            perror(path);
            continue;
        }
        if (S_ISDIR(st.st_mode)) {     /* подкаталог — обход рекурсивно */
            if (walk_dir(path, list) != 0) {
                closedir(d);
                return -1;
            }
        } else if (S_ISREG(st.st_mode)) {
            if (add_file(list, path, &st) != 0) {
                closedir(d);
                return -1;
            }
        }
        /* файлы других типов (ссылки, fifo, устройства) пропускаем */
    }
    if (closedir(d) != 0) {            /* контроль закрытия каталога */
        perror("closedir");
        return -1;
    }
    return 0;
}

/* Точное сравнение содержимого двух файлов одинакового размера;
 * чтение блоками по BUF_SIZE байт. 1 — содержимое совпадает */
static int same_content(const FileInfo *a, const FileInfo *b)
{
    FILE *fa, *fb;
    unsigned char bufa[BUF_SIZE], bufb[BUF_SIZE];
    size_t na, nb;
    int equal = 0;

    fa = fopen(a->path, "rb");         /* контроль открытия */
    if (fa == NULL) {
        perror(a->path);
        return 0;
    }
    fb = fopen(b->path, "rb");
    if (fb == NULL) {
        perror(b->path);
        fclose(fa);
        return 0;
    }
    while (!equal) {
        na = fread(bufa, 1, sizeof bufa, fa);
        nb = fread(bufb, 1, sizeof bufb, fb);
        if (ferror(fa) || ferror(fb)) {   /* контроль чтения */
            fprintf(stderr, "Ошибка чтения: %s или %s\n",
                    a->path, b->path);
            break;
        }
        if (na != nb || memcmp(bufa, bufb, na) != 0)
            break;                     /* содержимое различается */
        if (na == 0) {
            equal = 1;                 /* оба файла прочитаны до конца */
            break;
        }
    }
    fclose(fa);
    fclose(fb);
    return equal;
}

/* Права доступа в символьном виде: "-rw-r--r--" */
static void mode_to_str(mode_t mode, char str[11])
{
    strcpy(str, "----------");
    if (S_ISDIR(mode))
        str[0] = 'd';
    str[1] = (mode & S_IRUSR) ? 'r' : '-';
    str[2] = (mode & S_IWUSR) ? 'w' : '-';
    str[3] = (mode & S_IXUSR) ? 'x' : '-';
    str[4] = (mode & S_IRGRP) ? 'r' : '-';
    str[5] = (mode & S_IWGRP) ? 'w' : '-';
    str[6] = (mode & S_IXGRP) ? 'x' : '-';
    str[7] = (mode & S_IROTH) ? 'r' : '-';
    str[8] = (mode & S_IWOTH) ? 'w' : '-';
    str[9] = (mode & S_IXOTH) ? 'x' : '-';
}

/* Вывод сведений об одном файле в поток out (консоль или файл) */
static void print_info(FILE *out, const FileInfo *f)
{
    char date[32];
    char perm[11];
    struct tm *tm = localtime(&f->ctime);

    if (tm == NULL || strftime(date, sizeof date,
                               "%d.%m.%Y %H:%M:%S", tm) == 0)
        strcpy(date, "??.??.???? ??:??:??");
    mode_to_str(f->mode, perm);
    fprintf(out, "  %s\n", f->path);
    fprintf(out, "    размер: %ld байт, дата создания: %s,\n",
            (long) f->size, date);
    fprintf(out, "    права: %s, индексный дескриптор: %lu\n",
            perm, (unsigned long) f->ino);
}

int main(int argc, char *argv[])
{
    FileList list1 = { NULL, 0 };      /* файлы каталога 1 */
    FileList list2 = { NULL, 0 };      /* файлы каталога 2 */
    FILE *out;
    size_t i, j;
    int found = 0;

    if (argc != 4) {
        fprintf(stderr,
            "Использование: %s каталог1 каталог2 файл_результата\n",
            argv[0]);
        return 1;
    }
    if (walk_dir(argv[1], &list1) != 0 || walk_dir(argv[2], &list2) != 0) {
        free(list1.items);
        free(list2.items);
        return 1;
    }
    out = fopen(argv[3], "w");         /* контроль открытия результата */
    if (out == NULL) {
        perror(argv[3]);
        free(list1.items);
        free(list2.items);
        return 1;
    }
    fprintf(out, "Совпадающие по содержимому файлы:\n");
    printf("Совпадающие по содержимому файлы:\n");
    for (i = 0; i < list1.count; i++)
        for (j = 0; j < list2.count; j++) {
            if (list1.items[i].size != list2.items[j].size)
                continue;   /* разный размер — содержимое точно различно */
            if (!same_content(&list1.items[i], &list2.items[j]))
                continue;
            found = 1;
            print_info(stdout, &list1.items[i]);
            print_info(stdout, &list2.items[j]);
            printf("\n");
            print_info(out, &list1.items[i]);
            print_info(out, &list2.items[j]);
            fprintf(out, "\n");
        }
    if (!found) {
        printf("Совпадающих файлов не найдено.\n");
        fprintf(out, "Совпадающих файлов не найдено.\n");
    }
    if (fclose(out) != 0) {            /* контроль закрытия результата */
        perror("fclose");
        free(list1.items);
        free(list2.items);
        return 1;
    }
    free(list1.items);
    free(list2.items);
    return 0;
}
