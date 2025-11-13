#ifndef Sell_H
#define Sell_H

#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<sys/types.h>
#include<readline/readline.h>
#include<readline/history.h>
#include<string.h>

#define MAX_ARGS 64

#define MAX_ALIASES 100
#define MAX_ALIAS_LEN 100
#define MAX_ALIAS_VALUE_LEN 200

typedef struct {
    char **commands;
    int count;
    int capacity;
} CommandBuffer;

typedef struct {
    char name[MAX_ALIAS_LEN];
    char value[MAX_ALIAS_VALUE_LEN];
} Alias;

Alias aliases[MAX_ALIASES];
int alias_count = 0;

typedef struct ShellVar {
    char *name;
    char *value;
    struct ShellVar *next;
} ShellVar;

ShellVar *shell_vars = NULL;

typedef struct ShellFunc {
    char *name;
    char *body;
    struct ShellFunc *next;
} ShellFunc;

ShellFunc *shell_funcs = NULL;

ShellFunc *find_func(const char *name) {
    ShellFunc *current = shell_funcs;

    while (current != NULL) {
        if(strcmp(current->name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

#define FCONFIG_FILE_NAME ".fsellrc"
#define PATH_MAX_LEN 256

static char config_path[PATH_MAX_LEN];

int init_fconfig_path()
{
    const char *home = getenv("HOME");
    if (home == NULL) {
        fprintf(stderr, "Could not determine home directory.\n");
        return -1;
    }
    snprintf(config_path, sizeof(config_path), "%s/%s", home, FCONFIG_FILE_NAME);
    return 0;
}

#define ACONFIG_FILE_NAME ".asellrc"

static char aconfig_path[PATH_MAX_LEN];

int init_aconfig_path()
{
    const char *home = getenv("HOME");
    if (home == NULL)
    {
        fprintf(stderr, "Could not determine home directory.\n");
        return -1;
    }
    snprintf(aconfig_path, sizeof(aconfig_path), "%s/%s", home, ACONFIG_FILE_NAME);
    return 0;
}

#define HISTORY_FILE_NAME ".sell_history"
static char history_path[PATH_MAX_LEN];

int init_history_path()
{
    const char *home = getenv("HOME");
    if (home == NULL)
    {
        fprintf(stderr, "Could not determine home directory.\n");
        return -1;
    }
    snprintf(history_path, sizeof(history_path), "%s/%s", home, HISTORY_FILE_NAME);

    if (history_path == NULL) {
        fprintf(stderr, "Could not determine history file path.\n");
        return -1;
    }

    return 0;
}

#endif