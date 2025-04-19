#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <signal.h>
#include "shell.h"

#define MAXSIZE 4096
#define ARGMAX 20

int main() {
    set_signal_action();
    int argCount;
    char cwd[MAXSIZE];
    char input[MAXSIZE];
    char *pointer[ARGMAX];

    while(1) {
        getcwd(cwd, MAXSIZE);
        printf("%s ",cwd);

        if (!fgets(input, sizeof(input), stdin)) {
            if (feof(stdin)) {
                printf("\n%s\n","Bye Bye!");
                exit(0);
            } else continue;
        }

        if (input[0] != '\0' && input[strlen(input)-1] == '\n') {
            input[strlen(input)-1] = '\0';
        }
        if (input[0] == '\0' || input[0] == ' ') continue;

        parseCommand(input,pointer);
        removeQuotes(pointer);
        processCommands(pointer,cwd);
    }
}

void sigint_handler(int signal) {
    if (signal == SIGINT) {
        write(STDOUT_FILENO,"\n",1);
        fflush(stdout);
    }
}

void set_signal_action()
{
    struct sigaction signalAction;
    memset(&signalAction, 0, sizeof(signalAction));
    signalAction.sa_handler = sigint_handler;
    signalAction.sa_flags = 0;
    sigaction(SIGINT, &signalAction, NULL);
}
void processCommands(char *consoleInput[], char wd[]) {
    if (consoleInput[0] == NULL) return;
    
    if (strcmp(consoleInput[0],"cd") == 0 && consoleInput[1] != NULL) {
        if (chdir(consoleInput[1]) != 0) {
            char outStr[50];
            sprintf(outStr,"%s %s","AB Shell",consoleInput[1]); 
            perror(outStr);
        }
        return;
    }

    if (!strcmp(consoleInput[0], "exit")) {
        printf("%s\n","Bye Bye!");
        exit(1);
    }

    char *commandsMatrix[ARGMAX][MAXSIZE];

    /***
     * Each pipe represents a new row, each column in a row is a command
     * col1       col2     col3
     * commmand1 command2 command3 : row 0
     * pipe
     * command4 command5 command6 : row 1
     */
    
    int consoleTokens = 0;
    int pipes = 0, commands = 0;

    while (consoleInput[consoleTokens] != NULL) {
        if (strcmp(consoleInput[consoleTokens], "|") == 0) {
            commandsMatrix[pipes][commands] = NULL;
            pipes++;
            commands = 0;
        } else {
            commandsMatrix[pipes][commands++] = consoleInput[consoleTokens];
        }
        consoleTokens++;
    }
    commandsMatrix[pipes][commands] = NULL;
    pipes++;

    int pipefds[ARGMAX - 1][2];

    /***
     * fds for each row of piped commands
     * read write
     * pipefds[0] 0 1
     * pipeds[1] 0 1
     * pipefds[2] 0 1
     */

    for (int i = 0; i < pipes - 1; i++) (pipe(pipefds[i]));

    pid_t pids[pipes -1];
    int status[pipes -1];

    for (int rows = 0; rows < pipes; rows++) {
        pids[rows] = fork();
        if (pids[rows]  == 0) {

            char *inputFile = NULL;
            char *outputFile = NULL;
            int concatFile = 0;

            for (int cols = 0; commandsMatrix[rows][cols] != NULL; cols++) {
                if (strcmp(commandsMatrix[rows][cols], "<") == 0) {
                    inputFile = commandsMatrix[rows][cols + 1]; 
                    commandsMatrix[rows][cols] = NULL;  
                } else if (strcmp(commandsMatrix[rows][cols], ">") == 0) {
                    outputFile = commandsMatrix[rows][cols + 1];  
                    commandsMatrix[rows][cols] = NULL;  
                } else if (strcmp(commandsMatrix[rows][cols], ">>") == 0) {
                    outputFile = commandsMatrix[rows][cols + 1]; 
                    concatFile = 1;
                    commandsMatrix[rows][cols] = NULL;  
                }
            }

            if (inputFile != NULL) {
                int inputFd = open(inputFile, O_RDONLY);
                if (inputFd == -1) {
                    char outStr[50];
                    sprintf(outStr,"%s %s","AB Shell",inputFile); 
                    perror(outStr);
                    exit(1);
                }
                dup2(inputFd, STDIN_FILENO);
                close(inputFd);
            }

            if (outputFile != NULL) {
                int outputFd;
                if (concatFile) {
                    outputFd = open(outputFile, O_WRONLY | O_CREAT | O_APPEND, 0644);
                } else {
                    outputFd = open(outputFile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                }
                if (outputFd == -1) {
                    char outStr[50];
                    sprintf(outStr,"%s %s","AB Shell",outputFile); 
                    perror(outStr);
                    exit(1);
                }
                dup2(outputFd, STDOUT_FILENO);
                close(outputFd);
            }

            if (rows > 0) {
                dup2(pipefds[rows - 1][0], STDIN_FILENO);
            }

            if (rows < pipes - 1) {
                dup2(pipefds[rows][1], STDOUT_FILENO);
            }

            for (int j = 0; j < pipes - 1; j++) {
                close(pipefds[j][0]);
                close(pipefds[j][1]);
            }

            execvp(commandsMatrix[rows][0], commandsMatrix[rows]);
            char outStr[50];
            sprintf(outStr,"%s Command '%s' not found","AB Shell",commandsMatrix[rows][0]); 
            perror(outStr);
            exit(1);
        }
    }

    for (int i = 0; i < pipes - 1; i++) {
        close(pipefds[i][0]);
        close(pipefds[i][1]);
    }

    for (int i = 0; i < pipes; i++) {
        waitpid(pids[i],&(status[i]),0);
    }
}

void removeQuotes(char *args[]) {
    char *str;
    char *operate;
    while(*args != NULL) {
        str = *args;
        operate = *args;
        while(*str != '\0') {
            if (strchr("\"",*str) != NULL) {
                str++;
            } else {
                *operate = *str;
                str++;
                operate++;
            }
        }
        *operate = '\0';
        args++;
    }
}
    


void parseCommand(char *str, char *args[]) {
    *args = str;
    args++;

    do
    {
        if (strchr("\"",*str) != NULL) {
            str++;
            *args = str;
            while(strchr("\"",*str) == NULL) {
                str++;
            }
            str++;
        } else if (strchr(" ",*str) != NULL) {
            *str = '\0';
            str++;
            while (*str == ' ') str++;
            *args = str;
            args++;
        } else {
            str++;
        }
    } while (*str != '\0');
    *args = NULL;
    
}