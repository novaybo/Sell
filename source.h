#ifndef SOURCE_H
#define SOURCE_H

#include"built_ins.h"
#include"Sell.h"

int is_builtin(char *cmd);
int execute_builtin(char **args);
int is_func(char *cmd);
int execute_function(char **args);
int is_alias(char *cmd);
int execute_alias(const char *cmd);


int execute_line(char *line)
{
    pid_t pid;
    int status;
    char *args[MAX_ARGS];
    int i = 0;
    char *token = strtok(line, " \n\t");

    while(token != NULL && i < MAX_ARGS - 1)
    {
        args[i++] = token;
        token = strtok(NULL, " \t\n");
    }

    args[i] = NULL;

    if (is_builtin(args[0])) {
        return execute_builtin(args);
    } else if (is_func(args[0])) {
        return execute_function(args);
    } else if (is_alias(args[0])) {
        return execute_alias(args[0]);
    } else {
        pid = fork();

        if (pid == 0)
        {
            execvp(args[0], args);
            perror("execvp");
            exit(1);
        } else if (pid > 0) {
            waitpid(pid, &status, 0);
        } else {
            perror("fork");
        }
    }
    return 0;
}


#endif