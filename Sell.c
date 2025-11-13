#include"Sell.h"
#include"built_ins.h"



void load_functions_from_config()
{
    FILE *file = fopen(config_path, "r");
    if (!file) return;

    char line[1024];
    char current_func[256] = "";
    char func_body[8192] = "";

    while (shell_funcs != NULL)
    {
        ShellFunc *to_delete = shell_funcs;
        shell_funcs = shell_funcs->next;
        free(to_delete->name);
        free(to_delete->body);
        free(to_delete);
    }

    while (fgets(line, sizeof(line), file))
    {
        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0' || line[0] == '#') continue;

        if (strstr(line, "function") == line || (strchr(line, '(') && strchr(line, ')')))
        {
            char *name = line;
            if (strstr(line, "function ") == line)
            {
                name += 9;
            }

            char *paren = strchr(name, '(');
            char *space = strchr(name, ' ');
            char *end = paren ? paren : (space ? space : name + strlen(name));

            ShellFunc *new_func = (ShellFunc *)malloc(sizeof(ShellFunc));
            if (new_func == NULL) continue;

            size_t name_len = (size_t)(end - name);
            new_func->name = (char *)malloc(name_len + 1);
            if (new_func->name == NULL) {
                free(new_func);
                continue;
            }

            memcpy(new_func->name, name, name_len);
            new_func->name[name_len] = '\0';

            char *body_start = strchr(line, '{');
            if (body_start)
            {
                func_body[0] = '\0';
                strncat(func_body, body_start + 1, sizeof(func_body) - 1);

                while (strchr(func_body, '}') == NULL && fgets(line, sizeof(line), file))
                {
                    line[strcspn(line, "\n")] = '\0';
                    strncat(func_body, "\n", sizeof(func_body) - strlen(func_body) - 1);
                    strncat(func_body, line, sizeof(func_body) - strlen(func_body) - 1);
                }

                char *closing_brace = strchr(func_body, '}');
                if (closing_brace) *closing_brace = '\0';

                new_func->body = strdup(func_body);
                if (new_func->body == NULL) {
                    free(new_func->name);
                    free(new_func);
                    continue;
                }

                new_func->next = shell_funcs;
                shell_funcs = new_func;
            }
        }
    }
    fclose(file);
}

void load_aliases_from_config()
{
    FILE *file = fopen(aconfig_path, "r");
    if (!file) return;

    char line[1024];

    alias_count = 0;

    while (fgets(line, sizeof(line), file))
    {
        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0' || line[0] == '#') continue;

        if (strncmp(line, "alias ", 5) == 0)
        {
            char *equals = strchr(line + 6, '=');
            if (!equals) continue;

            size_t name_len = equals - (line + 6);
            size_t cmd_len = strlen(equals + 1);

            while (name_len > 0 && isspace(*(line + 6 + name_len - 1))) {
                name_len--;
            }

            strncpy(aliases[alias_count].name, line + 6, name_len);
            aliases[alias_count].name[name_len] = '\0';

            equals++;
            while (*equals && isspace(*equals)) equals++;

            strncpy(aliases[alias_count].value, equals, sizeof(aliases[alias_count].value) - 1);
            aliases[alias_count].value[sizeof(aliases[alias_count].value) - 1] = '\0';

            alias_count++;
            if (alias_count >= MAX_ALIASES) break;
        }
    }
    fclose(file);
}

int main()
{
    init_fconfig_path();

    init_aconfig_path();

    init_history_path();

    load_functions_from_config();

    load_aliases_from_config();

    rl_bind_key('\t', rl_complete);

    using_history();

    read_history(history_path);

    stifle_history(100);

    char *line;
    char *args[MAX_ARGS]; 
    pid_t pid;
    int status;

    while(1)
    {
        char cwd[100];
        getcwd(cwd, sizeof(cwd));
        char prompt[sizeof(cwd) + 3];
        sprintf(prompt, "%s > ", cwd);
        line = readline(prompt);
        add_history(line);

        if (!line) {
            printf("\n");
            break;
        }

        if (strlen(line) == 0) {
            free(line);
            continue;
        }

        int i = 0;
        char *token = strtok(line, " \n\t");

        while (token != NULL && i < MAX_ARGS - 1)
        {
            args[i++] = token;
            token = strtok(NULL, " \t\n");
        }

        args[i] = NULL;

        printf("\n");

        if (is_builtin(args[0])){
            execute_builtin(args);
        } else if (is_func(args[0])) {
            execute_function(args);
        } else if (is_alias(args[0])) {
            execute_alias(args[0]);
        } else {
            pid = fork();

            if (pid == 0) {
                execvp(args[0], args);
                perror("execvp");
                exit(1);
            } else if (pid > 0) {
                waitpid(pid, &status, 0);
            } else {
                perror("fork");
            }
        }

        printf("\n");

        write_history(history_path);

        free(line);
    }

    return EXIT_SUCCESS;
}