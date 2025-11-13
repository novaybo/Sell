#ifndef BUILT_INS_H
#define BUILT_INS_H

#include"Sell.h"
#include"source.h"
#include<dirent.h>


int is_builtin (char *command)
{
    char *builtins[] = {
        "exit", "cd", "export", "unset", "savfunc", "alias", "unalias", "source", ".", NULL
    };

    for (int i = 0; builtins[i] != NULL; i++)
    {
        if (strcmp(command, builtins[i]) == 0) {
            return 1;
        }
    }

    return 0;
}

int is_func (char *command)
{
    ShellFunc *func = find_func(command);
    if (func != NULL) {
        return 1;
    }
    return 0;
}

int is_alias (char *command)
{
    for (int i = 0; i < alias_count; i++)
    {
        if (strcmp(command, aliases[i].name) == 0) {
            return 1;
        }
    }

    return 0;
}

void display_environment() {
    extern char **environ;

    for (char **env=environ; *env != NULL; env++) {
        char *equal_sign = strchr(*env, '=');
        if (equal_sign != NULL) {
            *equal_sign = '\0';
            printf("%s=%s\n", *env, equal_sign + 1);
            *equal_sign = '=';
        } else {
            printf("%s\n", *env);
        }
    }
}

int is_valid_var(char *str) {
    char *equal_sign = strchr(str, '=');
    size_t name_length = equal_sign ? (size_t)(equal_sign - str) : strlen(str);

    if (name_length == 0) {
        return 0;
    }

    if (!(isalpha(str[0]) || str[0] == '_')) {
        return 0;
    }

    for (size_t i = 1; i < name_length; i++) {
        if (!(isalnum(str[i]) || str[i] == '_')) {
            return 0;
        }
    }
    return 1;
}

char *parse_value(char *value) {
    if (value[0] == '\0') {
        return value;
    }

    size_t len = strlen(value);
    
    if ((value[0] == '"' && value[len - 1] == '"') || (value[0] == '\'' && value[len - 1] == '\'')) {
        value[len - 1] = '\0';
        return value + 1;
    }

    return value;
}

int parse_and_set(char *arg) {
    
    if (!is_valid_var(arg)) {
        fprintf(stderr, "export: `%s': not a valid identifier\n", arg);
        return 0;
    }

    char *equal_sign = strchr(arg, '=');

    if (equal_sign == NULL) {
        char *existing_value = getenv(arg);

        if (existing_value != NULL) {
            setenv(arg, "", 1);
        }
        return 1;
    } else {
        *equal_sign = '\0';
        char *name = arg;
        char *value = equal_sign + 1;

        value = parse_value(value);

        if (setenv(name, value, 1) != 0) {
            perror("export");
            return 0;
        }
        return 1;
    }
}

int get_argc(char **args) {
    if(args == NULL) {
        return 0;
    }

    int count = 0;

    while (args[count] != NULL) {
        count++;
    }
    return count;
}

int unset_shell_var(const char *name) {
    ShellVar **current = &shell_vars;
    ShellVar *prev = NULL;

    while (*current != NULL) {
        if (strcmp((*current)->name, name) == 0) {
            ShellVar *to_delete = *current;
            *current = (*current)->next;
            free(to_delete->name);
            free(to_delete->value);
            free(to_delete);
            return 0;
        }
        current = &((*current)->next);
    }
    return -1;
}

int unset_env_var(const char *name) {
    return unsetenv(name);
}

void save_functions_to_config()
{
    FILE *file = fopen(config_path, "w");
    if (!file)
    {
        perror("failed to save function: no config file");
        return;
    }

    ShellFunc *current = shell_funcs;
    while (current != NULL)
    {
        fprintf(file, "function %s { %s }\n", current->name, current->body);
        current = current->next;
    }
    fclose(file);
}

void save_aliases_to_config()
{
    FILE *file = fopen(aconfig_path, "w");
    if (!file)
    {
        perror("failed to save alias: no config file!");
        return;
    }

    for (int i = 0; i < alias_count; i++)
    {
        fprintf(file, "alias %s='%s'\n", aliases[i].name, aliases[i].value);
    }
    fclose(file);
}

int unset_shell_func(const char *name) {
    ShellFunc **current = &shell_funcs;
    ShellFunc *prev = NULL;

    while (*current != NULL) {
        if(strcmp((*current)->name, name) == 0) {
            ShellFunc *to_delete = *current;
            *current = (*current)->next;

            free(to_delete->name);
            free(to_delete->body);
            free(to_delete);
            save_functions_to_config();
            return 0;
        }
        current = &(*current)->next;
    }
    return -1;
}

int define_shell_func(char *name, char *body)
{
    if (!is_valid_var(name)) return -1;

    if (find_func(name) != NULL)
    {
        fprintf(stderr, "savfunc: function '%s' already exists\n", name);
        return -1;
    }

    ShellFunc *new_func = (ShellFunc *)malloc(sizeof(ShellFunc));
    if (new_func == NULL) return -1;
    
    new_func->name = strdup(name);
    new_func->body = strdup(body);
    new_func->next = shell_funcs;
    shell_funcs = new_func;

    save_functions_to_config();

    return 0;
}

void list_aliases()
{
    for (int i = 0; i < alias_count; i++)
    {
        if (aliases[i].name == NULL || aliases[i].value == NULL) return;

        printf("alias %s='%s'\n", aliases[i].name, aliases[i].value);
    }
}

int add_alias(const char *name, const char *value)
{
    for (int i = 0; i < alias_count; i++)
    {
        if (strcmp(aliases[i].name, name) == 0)
        {
            fprintf(stderr, "alias: '%s' already exists\n", name);
            return -1;
        }
    }

    if (alias_count < MAX_ALIASES)
    {
        strncpy(aliases[alias_count].name, name, MAX_ALIAS_LEN - 1);
        strncpy(aliases[alias_count].value, value, MAX_ALIAS_LEN - 1);
        aliases[alias_count].name[MAX_ALIAS_LEN - 1] = '\0';
        aliases[alias_count].value[MAX_ALIAS_LEN - 1] = '\0';
        alias_count++;
        save_aliases_to_config();
        return 0;
    } else
    {
        fprintf(stderr, "alias: maximum number of aliases reached\n");
        return -1;
    }
    return -1;
}

int source_file(const char *filename, int line_number)
{
    FILE *file = fopen(filename, "r");

    if (file == NULL)
    {
        perror("source");
        return -1;
    }

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    int current_line = 0;

    while (read = getline(&line, &len, file) != -1)
    {
        current_line++;

        char *trimmed = line;
        while (*trimmed == ' ' || *trimmed == '\t' || *trimmed == '#')
        {
            continue;
        }

        if (line[read -1] == '\n')
        {
            line[read -1] = '\0';
        }

        execute_line(trimmed);
    }

    free(line);
    fclose(file);
    return 0;
}

int execute_builtin (char **args)
{
    if (args[0] == NULL) {
        return 1;
    }

    if (strcmp(args[0], "exit") == 0) {
        int exit_status = 0;
        if (args[1] != NULL) {
            exit_status = atoi(args[1]);
        }
        exit(exit_status);
    } else if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "cd: missing argument\n");
            return 1;
        } else if (strcmp(args[1], "--") == 0) {
            char *home = getenv("HOME");
            if (home == NULL) {
                fprintf(stderr, "cd: HOME environment variable not set\n");
                return 1;
            }

            if (chdir(home) != 0) {
                perror("cd");
                return 1;
            }
        } else if (strcmp(args[1], "-") == 0) {
            char *oldpwd = getenv("OLDPWD");
            if (oldpwd == NULL) {
                fprintf(stderr, "cd: OLDPWD not set\n");
                return 1;
            }

            if (chdir(oldpwd) != 0) {
                perror("cd");
                return 1;
            }

            printf("%s\n", oldpwd);
        } else {
            if (chdir(args[1]) != 0) {
                perror("cd");
                return 1;
            }
        }
    } else if (strcmp(args[0], "export") == 0) {
        if (args[1] == NULL) {
            display_environment();
            return 0;
        }

        int status = 0;

        for(int i = 1; args[i] != NULL; i++) {
            if (!parse_and_set(args[i])) {
                status = 1;
            }
        }
        return status;
    } else if (strcmp(args[0], "unset") == 0) {

        int argc = get_argc(args);

        if(argc < 2) {
            fprintf(stderr, "unset usage: unset [-v] [-f] [name ...]\n");
            fprintf(stderr, "  -v    treat each name as sell variable\n");
            fprintf(stderr, "  -f    treat each name as function\n");
            return 1;
        }

        int unset_vars = 1;
        int unset_funcs = 0;
        int status = 0;
        int i = 1;

        while(i < argc && args[i][0] == '-') {
            if (strcmp(args[i], "-v") == 0) {
                unset_vars = 1;
                unset_funcs = 0;
            } else if (strcmp(args[i], "-f") == 0) {
                unset_funcs = 1;
                unset_vars = 0;
            } else {
                fprintf(stderr, "unset: invalid option  '%s'\n", args[i]);
                return 1;
            }
            i++;
        }

        if (i >= argc) {
            fprintf(stderr, "unset: no variable or function name provided\n");
            return 1;
        }

        for (; i < argc; i++) {
            char *name = args[i];

            if(!is_valid_var(name)) {
                fprintf(stderr, "unset: `%s': not a valid identifier\n", name);
                status = 1;
                continue;
            }

            if (unset_vars) {
                if (unset_shell_var(name) == 0) {
                    continue;
                }

                if (unset_env_var(name) != 0) {
                    fprintf(stderr, "unset: '%s': no such variable\n", name);
                    status = 1;
                }
            } else if (unset_funcs) {
                if (unset_shell_func(name) != 0) {
                    fprintf(stderr, "unset: '%s': no such function\n", name);
                    status = 1;
                }
            }
        }
        return status;
    } else if (strcmp(args[0], "savfunc") == 0) {

        int argc = get_argc(args);

        if (argc < 2)
        {
            fprintf(stderr, "savfunc usage: function_name { body; }\n");
            return 1;
        }

        char *name = args[1];
        char body[1024] = "";

        int body_start = -1;

        for (int i = 2; i < argc; i++)
        {
            if (strcmp(args[i], "{") == 0)
            {
                body_start = i + 1;
                break;
            }
        }

        if (body_start == -1 || body_start >= argc)
        {
            fprintf(stderr, "savfunc: missing function body\n");
            return 1;
        }

        for (int i = body_start; i < argc; i++)
        {
            if (strcmp(args[i], "}") == 0) break;
            if (i > body_start) strcat(body, " ");
            strcat(body, args[i]);
        }

        if (define_shell_func(name, body) != 0)
        {
            fprintf(stderr, "savfunc: failed to define and save function '%s'\n", name);
            return 1;
        }

        printf("Function '%s' defined and saved.\n", name);
        return 0;

    } else if (strcmp(args[0], "alias") == 0)
    {
        if (args[1] == NULL)
        {
            list_aliases();
            return 0;
        }

        int argc = get_argc(args);
        char name[MAX_ALIAS_LEN] = "";
        char value[MAX_ALIAS_VALUE_LEN] = "";

        if (argc > 2)
        {
            char *equal_in_first = strchr(args[1], '=');
            int val_start = -1;

            if (equal_in_first != NULL)
            {
                size_t nlen = (size_t)(equal_in_first - args[1]);
                if (nlen >= sizeof(name)) nlen = sizeof(name) - 1;
                strncpy(name, args[1], nlen);
                name[nlen] = '\0';

                char *after = equal_in_first + 1;
                if (*after != '\0')
                {
                    strncat(value, after, MAX_ALIAS_LEN - 1 - strlen(value));
                }
                val_start = 2;
            }
            else if (argc >= 3 && strcmp(args[2], "=") == 0)
            {
                strncpy(name, args[1], MAX_ALIAS_LEN - 1);
                name[MAX_ALIAS_LEN - 1] = '\0';
                val_start = 3;
            }
            else
            {
                fprintf(stderr, "alias: invalid format. use: alias name = value or alias name=value\n");
                return 1;
            }

            for (int i = val_start; i < argc; i++)
            {
                if (strlen(value) + 1 < MAX_ALIAS_LEN) strncat(value, " ", MAX_ALIAS_LEN - 1 - strlen(value));
                strncat(value, args[i], MAX_ALIAS_LEN - 1 - strlen(value));
            }

            if (value[0] == '"' || value[0] == '\'')
            {
                char q = value[0];
                size_t len = strlen(value);
                if (len > 0 && value[len -1] == q) value[len -1] = '\0';
                memmove(value, value + 1, strlen(value));
            }

            if (name[0] == '\0')
            {
                fprintf(stderr, "alias: missing name\n");
                return 1;
            }

            if (value[0] == '\0')
            {
                fprintf(stderr, "alias: missing value for alias '%s'\n", name);
                return 1;
            }

            if (add_alias(name, value) != 0)
            {
                fprintf(stderr, "alias: failed ti add alias '%s'\n", name);
                return 1;
            }

            return 0;
        }
    } else if (strcmp(args[0], "unalias") == 0)
    {
        if (args[1] == NULL)
        {
            fprintf(stderr, "unalias usage: unalias alias_name\n");
            return 1;
        }

        for (int i = 0; i < alias_count; i++)
        {
            if (strcmp(aliases[i].name, args[1]) == 0)
            {
                for (int j = i; j < alias_count - 1; j++)
                {
                    strncpy(aliases[j].name, aliases[j + 1].name, MAX_ALIAS_LEN);
                    strncpy(aliases[j].value, aliases[j + 1].value, MAX_ALIAS_LEN);
                }
                alias_count--;
                save_aliases_to_config();
                printf("Alias '%s' removed.\n", args[1]);
                return 0;
            }
        }
        fprintf(stderr, "unalias: alias '%s' not found\n", args[1]);
    } else if (strcmp(args[0], "source") == 0 || strcmp(args[0], ".") == 0)
    {
        if (args[1] == NULL)
        {
            fprintf(stderr, "source: filename argument required\n");
            return 1;
        }

        return source_file(args[1], 0);
    }
    return 0;
}

int execute_function (char **args)
{
    ShellFunc *func = find_func(args[0]);
    if (func == NULL)
    {
        fprintf(stderr, "Function '%s' not found\n", args[0]);
        return 1;
    }

    char *body_copy = strdup(func->body);
    if (body_copy == NULL)
    {
        perror("strdup");
        return 1;
    }

    char *saveptr1;
    char *token = __strtok_r(body_copy, ";", &saveptr1);

    while (token != NULL)
    {
        char *trimmed = token;
        while (isspace((unsigned char)*trimmed)) trimmed++;

        if (*trimmed != '\0')
        {
            char *body_args[MAX_ARGS];
            int i = 0;
            char *saveptr2;
            char *arg = __strtok_r(trimmed, " \t", &saveptr2);

            while (arg != NULL && i < MAX_ARGS -1)
            {
                body_args[i++] = arg;
                arg = __strtok_r(NULL, " \t", &saveptr2);
            }

            body_args[i] = NULL;

            if (body_args[0] != NULL)
            {
                if (is_builtin(body_args[0]))
                {
                    execute_builtin(body_args);

                } else if (is_func(body_args[0]))
                {
                    execute_function(body_args);

                } else
                {
                    pid_t pid = fork();
                    if (pid == 0)
                    {
                        execvp(body_args[0], body_args);
                        perror("execvp");
                        _exit(127);
                    } else if (pid > 0)
                    {
                        int status;
                        waitpid(pid, &status, 0);
                    }else
                    {
                        perror("fork");
                    }
                }
            }
        }
        token = __strtok_r(NULL, ";", &saveptr1);
    }
    free(body_copy);
    return 0;
}

int execute_alias(const char *name)
{
    for (int idx = 0; idx < alias_count; idx++)
    {
        if (strcmp(aliases[idx].name, name) == 0)
        {
            char *alias_value = aliases[idx].value;
            char *copy = strdup(alias_value);
            if (copy == NULL)
            {
                perror("strdup");
                return 1;
            }

            char *args[MAX_ARGS];
            int argc = 0;
            char *saveptr;
            char *token = __strtok_r(copy, " \t", &saveptr);

            while (token != NULL && argc < MAX_ARGS - 1)
            {
                args[argc++] = token;
                token = __strtok_r(NULL, " \t", &saveptr);
            }

            args[argc] = NULL;

            if (argc == 0)
            {
                free(copy);
                return 0;
            }

            int status = 0;

            if (is_builtin(args[0]))
            {
                status = execute_builtin(args);
            }
            else if (is_func(args[0]))
            {
                status = execute_function(args);
            }
            else
            {
                pid_t pid = fork();
                if (pid == 0)
                {
                    execvp(args[0], args);
                    perror("execvp");
                    _exit(127);
                }
                else if (pid > 0)
                {
                    int wstatus;
                    if (waitpid(pid, &wstatus, 0) == -1)
                    {
                        perror("waitpid");
                        status = 1;
                    }
                    else
                    {
                        if (WIFEXITED(wstatus)) status = WEXITSTATUS(wstatus);
                        else status = 1;
                    }
                }
                else
                {
                    perror("fork");
                    status = 1;
                }
            }
            free(copy);
            return status;
        }
    }
    return -1;
}


#endif