#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>

#define NHASH 9997
#define MULT 31

typedef struct Line {
    int lineno;
    struct Line *next;
} Line;

typedef struct Symbol {
    char *name;
    Line *lines;
    struct Symbol *next;
} Symbol;

static Symbol *symtab[NHASH];

/* Hash insensible a mayúsculas */
unsigned symhash(const char *sym)
{
    unsigned int hash = 0;
    unsigned char c;

    while ((c = (unsigned char)*sym++))
        hash = hash * MULT + tolower(c);

    return hash % NHASH;
}

/* Búsqueda o inserción en tabla hash */
Symbol *lookup(const char *sym)
{
    unsigned int hash = symhash(sym);
    Symbol *sp;

    for (sp = symtab[hash]; sp != NULL; sp = sp->next) {
        if (strcasecmp(sp->name, sym) == 0)
            return sp;
    }

    sp = malloc(sizeof(Symbol));
    if (!sp) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    sp->name = strdup(sym);
    if (!sp->name) {
        perror("strdup");
        exit(EXIT_FAILURE);
    }

    sp->lines = NULL;
    sp->next = symtab[hash];
    symtab[hash] = sp;

    return sp;
}

/* Agregar número de línea a la palabra */
void add_line(Symbol *sym, int lineno)
{
    Line *lp = sym->lines;

    if (lp && lp->lineno == lineno)
        return; /* evitar duplicados en misma línea */

    Line *newline = malloc(sizeof(Line));
    if (!newline) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    newline->lineno = lineno;
    newline->next = sym->lines;
    sym->lines = newline;
}

/* Imprimir concordancia */
void print_concordance(void)
{
    for (int i = 0; i < NHASH; i++) {
        for (Symbol *sp = symtab[i]; sp != NULL; sp = sp->next) {
            printf("%s:", sp->name);
            for (Line *lp = sp->lines; lp != NULL; lp = lp->next)
                printf(" %d", lp->lineno);
            printf("\n");
        }
    }
}

/* Liberar memoria */
void free_concordance(void)
{
    for (int i = 0; i < NHASH; i++) {
        Symbol *sp = symtab[i];
        while (sp) {
            Symbol *tmp = sp;
            Line *lp = sp->lines;
            while (lp) {
                Line *ltmp = lp;
                lp = lp->next;
                free(ltmp);
            }
            free(sp->name);
            sp = sp->next;
            free(tmp);
        }
    }
}

int main(void)
{
    char word[256];
    int lineno = 1;
    int c;

    while ((c = getchar()) != EOF) {
        if (isalpha(c)) {
            int i = 0;
            word[i++] = c;

            while (i < 255 && (c = getchar()) != EOF && isalpha(c))
                word[i++] = c;

            word[i] = '\0';

            Symbol *sym = lookup(word);
            add_line(sym, lineno);

            if (c == '\n')
                lineno++;
        } else if (c == '\n') {
            lineno++;
        }
    }

    print_concordance();
    free_concordance();
    return 0;
}
