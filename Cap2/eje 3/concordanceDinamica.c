#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>

#define INITIAL_SIZE 1024
#define LOAD_FACTOR 0.75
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

static Symbol **symtab = NULL;
static size_t table_size = 0;
static size_t symbol_count = 0;

/* Inicializar tabla */
void init_table(void)
{
    table_size = INITIAL_SIZE;
    symtab = calloc(table_size, sizeof(Symbol *));
    if (!symtab) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }
}

/* Hash insensible a mayúsculas */
unsigned symhash(const char *sym, size_t size)
{
    unsigned int hash = 0;
    unsigned char c;

    while ((c = (unsigned char)*sym++))
        hash = hash * MULT + tolower(c);

    return hash % size;
}

/* Redimensionar tabla */
void resize_table(void)
{
    size_t new_size = table_size * 2;
    Symbol **newtab = calloc(new_size, sizeof(Symbol *));
    if (!newtab) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < table_size; i++) {
        Symbol *sp = symtab[i];
        while (sp) {
            Symbol *next = sp->next;

            unsigned hash = symhash(sp->name, new_size);

            sp->next = newtab[hash];
            newtab[hash] = sp;

            sp = next;
        }
    }

    free(symtab);
    symtab = newtab;
    table_size = new_size;
}

/* Búsqueda o inserción */
Symbol *lookup(const char *sym)
{
    if (symbol_count > table_size * LOAD_FACTOR)
        resize_table();

    unsigned hash = symhash(sym, table_size);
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

    symbol_count++;

    return sp;
}

/* Agregar número de línea */
void add_line(Symbol *sym, int lineno)
{
    Line *lp = sym->lines;

    if (lp && lp->lineno == lineno)
        return;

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
    for (size_t i = 0; i < table_size; i++) {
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
    for (size_t i = 0; i < table_size; i++) {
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

    free(symtab);
}

/* Programa principal */
int main(void)
{
    init_table();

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
