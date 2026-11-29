/*
 * Operatsion tizimlar fani - 4-topshiriq
 * Mavzu: Mini shell (fork, exec, wait, pipe, dup2)
 *
 * Imkoniyatlar:
 *   - oddiy buyruqlarni ishga tushirish (fork + execvp + waitpid)
 *   - ichki buyruqlar: cd, help, exit
 *   - pipe:               ls | grep c | wc -l
 *   - yo'naltirish:       cmd > fayl,  cmd >> fayl,  cmd < fayl
 *   - fon rejimi:         sleep 5 &
 *
 * Eslatma: | < > >> & belgilari atrofida bo'sh joy bo'lishi kerak.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_LINE 1024
#define MAX_TOKENS 128
#define MAX_ARGS 64
#define MAX_CMDS 16

typedef struct {
    char *argv[MAX_ARGS];
    char *infile;
    char *outfile;
    int append;
} Command;

/* Qatorni bo'sh joy bo'yicha so'zlarga ajratadi */
static int tokenize(char *line, char **tokens)
{
    int n = 0;
    char *tok = strtok(line, " \t\r\n");

    while (tok != NULL) {
        if (n >= MAX_TOKENS - 1) {
            fprintf(stderr, "mini-shell: buyruq juda uzun\n");
            return -1;
        }
        tokens[n++] = tok;
        tok = strtok(NULL, " \t\r\n");
    }
    tokens[n] = NULL;
    return n;
}

/* tokens[start..end) oralig'ini bitta Command ga aylantiradi */
static int parse_command(char **tokens, int start, int end, Command *cmd)
{
    int n = 0;

    cmd->infile = NULL;
    cmd->outfile = NULL;
    cmd->append = 0;

    for (int i = start; i < end; i++) {
        if (strcmp(tokens[i], "<") == 0 || strcmp(tokens[i], ">") == 0 ||
            strcmp(tokens[i], ">>") == 0) {
            if (i + 1 >= end) {
                fprintf(stderr, "mini-shell: '%s' dan keyin fayl nomi kerak\n",
                        tokens[i]);
                return -1;
            }
            if (strcmp(tokens[i], "<") == 0) {
                cmd->infile = tokens[++i];
            } else {
                cmd->append = (tokens[i][1] == '>');
                cmd->outfile = tokens[++i];
            }
        } else {
            if (n >= MAX_ARGS - 1) {
                fprintf(stderr, "mini-shell: argumentlar juda ko'p\n");
                return -1;
            }
            cmd->argv[n++] = tokens[i];
        }
    }
    cmd->argv[n] = NULL;

    if (n == 0) {
        fprintf(stderr, "mini-shell: bo'sh buyruq\n");
        return -1;
    }
    return 0;
}

/* Ichki buyruqlar. 1 qaytarsa - buyruq bajarildi, 0 - ichki buyruq emas */
static int run_builtin(Command *cmd)
{
    const char *name = cmd->argv[0];

    if (strcmp(name, "exit") == 0) {
        printf("Xayr!\n");
        exit(0);
    }
    if (strcmp(name, "cd") == 0) {
        const char *dir = cmd->argv[1] ? cmd->argv[1] : getenv("HOME");
        if (dir == NULL || chdir(dir) != 0)
            perror("cd");
        return 1;
    }
    if (strcmp(name, "help") == 0) {
        printf("Mini shell buyruqlari:\n"
               "  cd [papka]       papkani almashtirish\n"
               "  help             shu yordam\n"
               "  exit             chiqish\n"
               "  a | b            pipe\n"
               "  a > f, a >> f    chiqishni faylga yo'naltirish\n"
               "  a < f            kirishni fayldan olish\n"
               "  a &              fon rejimida ishga tushirish\n");
        return 1;
    }
    return 0;
}

/* Pipeline ni ishga tushiradi: har bir buyruq uchun fork + execvp */
static void run_pipeline(Command *cmds, int n, int background)
{
    int pipes[MAX_CMDS][2];
    pid_t pids[MAX_CMDS];

    for (int i = 0; i < n - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            return;
        }
    }

    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            break;
        }

        if (pids[i] == 0) {
            /* ---- bola jarayon ---- */
            signal(SIGINT, SIG_DFL);

            if (i > 0)
                dup2(pipes[i - 1][0], STDIN_FILENO);
            if (i < n - 1)
                dup2(pipes[i][1], STDOUT_FILENO);

            for (int j = 0; j < n - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            if (cmds[i].infile) {
                int fd = open(cmds[i].infile, O_RDONLY);
                if (fd < 0) {
                    perror(cmds[i].infile);
                    _exit(1);
                }
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (cmds[i].outfile) {
                int flags = O_WRONLY | O_CREAT |
                            (cmds[i].append ? O_APPEND : O_TRUNC);
                int fd = open(cmds[i].outfile, flags, 0644);
                if (fd < 0) {
                    perror(cmds[i].outfile);
                    _exit(1);
                }
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            execvp(cmds[i].argv[0], cmds[i].argv);
            fprintf(stderr, "mini-shell: %s: buyruq topilmadi\n",
                    cmds[i].argv[0]);
            _exit(127);
        }
    }

    /* ---- ota jarayon ---- */
    for (int i = 0; i < n - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (background) {
        printf("[fon] pid=%d\n", (int)pids[n - 1]);
        return;
    }

    for (int i = 0; i < n; i++) {
        int status;
        if (pids[i] > 0)
            waitpid(pids[i], &status, 0);
    }
}

int main(void)
{
    char line[MAX_LINE];
    char *tokens[MAX_TOKENS];
    Command cmds[MAX_CMDS];

    /* Ctrl+C shell'ni o'chirmasin, faqat bola jarayonni to'xtatsin */
    signal(SIGINT, SIG_IGN);

    printf("Mini shell. Yordam uchun 'help', chiqish uchun 'exit'.\n");

    for (;;) {
        /* Tugagan fon jarayonlarni yig'ib olamiz (zombi bo'lmasligi uchun) */
        while (waitpid(-1, NULL, WNOHANG) > 0)
            ;

        char cwd[512];
        if (getcwd(cwd, sizeof(cwd)) == NULL)
            strcpy(cwd, "?");
        printf("mini-shell:%s$ ", cwd);
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\nXayr!\n");
            break; /* Ctrl+D */
        }

        int ntok = tokenize(line, tokens);
        if (ntok <= 0)
            continue;

        int background = 0;
        if (strcmp(tokens[ntok - 1], "&") == 0) {
            background = 1;
            tokens[--ntok] = NULL;
            if (ntok == 0)
                continue;
        }

        /* Tokenlarni '|' bo'yicha buyruqlarga bo'lamiz */
        int ncmd = 0, start = 0, ok = 1;
        for (int i = 0; i <= ntok && ok; i++) {
            if (i == ntok || strcmp(tokens[i], "|") == 0) {
                if (ncmd >= MAX_CMDS) {
                    fprintf(stderr, "mini-shell: pipe juda ko'p\n");
                    ok = 0;
                } else if (parse_command(tokens, start, i, &cmds[ncmd]) < 0) {
                    ok = 0;
                } else {
                    ncmd++;
                    start = i + 1;
                }
            }
        }
        if (!ok || ncmd == 0)
            continue;

        if (ncmd == 1 && run_builtin(&cmds[0]))
            continue;

        run_pipeline(cmds, ncmd, background);
    }

    return 0;
}
