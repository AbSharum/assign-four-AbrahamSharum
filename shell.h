void parseCommand(char *str, char **args);
char* readArgs(char * argc, char *argv[]);
void removeQuotes(char *args[]);
void changeDirectory(char *command);
void processCommands(char *commands[], char wd[]);
int isDir(char *path);
void sigint_handler(int signal);
void set_signal_action();