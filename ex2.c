#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>


int succces_count = 0;
int typ = 0;
int alias_active = 0;
int index_jobs = 1;

typedef struct Node { // saving the aliases commands
    char *first_command;
    char *second_command;
    char *key_command;
    struct Node *next;
} Node;

typedef struct LinekdList {
    struct Node *head;
} LinekdList;

typedef struct ProcessNode { // saving process
    int index;
    pid_t pid;
    char *name;
    struct ProcessNode *next;
} ProcessNode;

typedef struct LinekdListProcess {
    struct ProcessNode *head;
} LinekdListProcess;

LinekdListProcess *Process ;

LinekdList *aliasFunction(char *command, int *apo_count, LinekdList *list);
void ScriptReading(int succces_count);
int StartPrompt(int *script_lines, int *apo_count, LinekdList *list, int index, ProcessNode *Process);
void EchoFunction(int succces_count, int apo_count);
Node *create_node(char *first_command, char *second_command);
void alias(LinekdList *list, char *first_command, char *second_command, int *alias_active);
void unalias(LinekdList *list, char *key_command, int *alias_active, int *succces_count);
void AliasPrintList(LinekdList *list, int *alias_active, int *succces_count);
int count_argument(int *first, int *second, int *third, int *fif);
char *StringSearch(LinekdList *list, char *command, int typ);
int StringSearchSwiping(LinekdList *list, char *first_commend, char *second_commend, int *alias_active);
int SourceScriptReading(char *filename, int *script_lines, int *apo_count, LinekdList *list, LinekdListProcess *Process);
void ExecCommand(char *command, char *first_command, char *first_argument, char *second_argument, char *third_argument, char *fif_argument, int num_of_arg, LinekdList *list);
int StringScanning(int *script_lines, int *apo_count, LinekdList *list, char *command, int typ, int index, LinekdListProcess *Process);
int divide_ump(int ump_count, int sr_count, char *command, int *script_lines, int *apo_count, LinekdList *list, int typ, LinekdListProcess *Process);
void saving_backround(char *command, int *sucecs_count, char *first_arg, char *second_arg, char *thiord_arg, char *fif_arg, pid_t pid, int index, LinekdListProcess *Process);
void remove_process( LinekdListProcess *Process, int index);
void process_status_check(pid_t pid, LinekdListProcess *Process);
void print_process_list(LinekdListProcess *Process);
void handleErrorRedirection(char *input);
void freeall(char *command, char *first_command, char *first_argument, char *second_argument, char *third_argument, char *fif_argument);
void remove_quotes(char *input);
void handler(int num);

int main(void) {
    int d = 0;
    int *script_lines = (int *)malloc(sizeof(int));
    int *apo_count = (int *)malloc(sizeof(int));
    *script_lines = 0, *apo_count = 0;
    LinekdList *list = (LinekdList *)malloc(sizeof(LinekdList));
    Process= (LinekdListProcess *)malloc(sizeof(LinekdListProcess));
    Process->head = NULL;
    list->head = NULL;
    //install signal handler
    struct sigaction sa;
    sa.sa_handler = handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGCHLD,&sa,NULL);
    while (d == 0) {
        d = StartPrompt(script_lines, apo_count, list, index_jobs, Process);
    }
    printf("%d", *apo_count);
    free(script_lines);
    free(apo_count);

    Node *current = list->head;
    while (current != NULL) {
        Node *temp = current;
        current = current->next;
        free(temp->first_command);
        free(temp->second_command);
        free(temp->key_command);
        free(temp);
    }
    free(list);
    return 0;
}

int StartPrompt(int *script_lines, int *apo_count, LinekdList *list, int index, ProcessNode *Process) {
    printf("#cmd:%d|#alias:%d|#script lines:%d>", succces_count, alias_active, *script_lines);

    char *command; // the command
    char temp[2024];
    fgets(temp, sizeof(temp), stdin);
    command = (char *)malloc(strlen(temp) + 1);
    memset(command, (int)NULL, sizeof(command));
    strcpy(command, temp); // copying the string

    int ump_count = 0, sr_count = 0;

    for (int i = 0; command[i] != '\n'; i++) { // scanning for && and || and 2>
        if (command[i] == '2' && command[i + 1] == '>') {
            handleErrorRedirection(command);
            return 0;
        }
        if (command[i] == '&')
            ump_count++;
        if (command[i] == '|' && command[i + 1] == '|')
            sr_count++;
    }
    if (ump_count == 0 && sr_count == 0) {
        int finish = StringScanning(script_lines, apo_count, list, command, 0, index, Process);
        return finish;
    }
    if (ump_count == 1 && sr_count == 0) {
        int finish = StringScanning(script_lines, apo_count, list, command, 4, index, Process);
        return finish;
    }
    if (ump_count > 1 && ump_count%2==0|| sr_count>0) {
        int finish = divide_ump(ump_count, sr_count, command, script_lines, apo_count, list, 0, Process);
        return finish;
    } else{
        int finish = divide_ump(ump_count, sr_count, command, script_lines, apo_count, list, 4, Process);
        return finish;
    }
}

int StringScanning(int *script_lines, int *apo_count, LinekdList *list, char *command, int typ, int index, LinekdListProcess *Process) {
    int command_size = 0, num_of_arg = 0, first_commend_size = 0, second_commend_size = 0, third_commend_size = 0, fif_commend_size = 0;
    char alias_command[] = "alias", exit_command[] = "exit_shell", source_command[] = "source", unalias_command[] = "unalias", jobs_command[] = "jobs", error_command[] = "2>"; // defining all the commands

    for (int i = 0; command[i] != '\n' && command[i] != '\0'; i++) { // if the input is beyond 2024
        if (i == 2025) {
            printf("not legal: string is too long ");
            return 0;
        }
    }

    int counter_apo = 0; // counting the number of Apostrophes in total
    for (int j = 0; command[j] != '\n' && command[j] != '\0'; j++) {
        if (command[j] == 34 && counter_apo == 1) {
            counter_apo--;
            (*apo_count)++;
        } else if (command[j] == 34 && counter_apo == 0)
            counter_apo++;
    }

    int i = 0, counter = 0, finish = 0;

    if (typ == 4) {
        for (int i = 0; command[i] != '\n'&& command[i]!=NULL; i++) {
            if (command[i] == '&')
                command[i] = '\0';
        }
    }

    while (command[i] == 32)// skipping to the next argument
        i++;

    int temp = i;

    while (command[i] != 32 && command[i] != '\n' && command[i] != NULL) { // checking the first command size
        command_size++;
        i++;
    }

    char *first_command = (char *)malloc(command_size * sizeof(char));
    memset(first_command, (int)NULL, sizeof(first_command));
    for (int j = 0; temp < i; j++, temp++) {// copying the command into a string
        first_command[j] = command[temp];
        counter++;
    }

    if (strncmp(first_command, jobs_command, 4) == 0) {
        print_process_list(Process);
        return 0;
    }

    if (strncmp(first_command, alias_command, 5) == 0) { // checking if the command is "alias"
        if (strncmp(first_command, alias_command, 5) == 0) {
            int *typ_aliass = (int *)malloc(sizeof(int));
            while (i < 2025) {
                if (command[i] != '\n') {
                    *typ_aliass = 1; // "alias"
                    aliasFunction(command, apo_count, list);
                    free(typ_aliass);
                    if (typ == 3)
                        return 2;
                    return 0;
                }
                if (command[i] == '\n') {
                    *typ_aliass = 2; // "alias ----- alone"
                    aliasFunction(command, apo_count, list);
                    free(typ_aliass);
                    if (typ == 3)
                        return 2;
                    return 0;
                }
                i++;
            }
        }
    }
    if (strncmp(first_command, unalias_command, 7) == 0) {// "unalias"
        int *typ_alias = (int *)malloc(sizeof(int));
        *typ_alias = 0;
        aliasFunction(command, apo_count, list);
        free(typ_alias);
        if (typ == 3)
            return 2;
        return 0;
    }

    if (typ != 1) {
        if (strncmp(first_command, source_command, 6) == 0) { // source
            char *filename = strtok(command + 7, " \n"); // file name
            SourceScriptReading(filename, script_lines, apo_count, list, Process);
            return 0;
        }
    }

    while (command[i] == 32 || command[i] == '=')// skipping to the next argument
        i++;

    command_size = 0;
    temp = i;

    if (command[i] == 34) {
        i++;
        while (command[i] != 34 && command[i] != '\n') { // checking the first argument size with apostrophes
            command_size++;
            i++;
        }
        i++;
    } else {
        while (command[i] != 32 && command[i] != '\n' && command[i] != NULL) { // checking the first argument size
            command_size++;
            i++;
        }
    }

    char *first_argument = (char *)malloc(command_size * sizeof(char));
    memset(first_argument, (int)NULL, sizeof(first_argument));
    for (int j = 0; temp < i; j++, temp++) {// copying the first argument into a string
        first_argument[j] = command[temp];
        counter++;
    }

    while (command[i] == 32)// skipping to the next argument
        i++;

    first_commend_size = command_size;

    command_size = 0;
    temp = i;

    if (command[i] == 34) {
        i++;
        while (command[i] != 34 && command[i] != '\n') { // checking the second argument size with apostrophes
            command_size++;
            i++;
        }
        i++;
    } else {
        while (command[i] != 32 && command[i] != '\n' && command[i] != NULL) { // checking the second argument size
            command_size++;
            i++;
        }
    }

    char *second_argument = (char *)malloc(command_size * sizeof(char));
    memset(second_argument, (int)NULL, sizeof(second_argument));
    for (int j = 0; temp < i; j++, temp++) {// copying the second argument into a string
        second_argument[j] = command[temp];
        counter++;
    }

    while (command[i] == 32)// skipping to the next argument
        i++;

    second_commend_size = command_size;

    command_size = 0;

    if (command[i] == 34) {
        i++;
        while (command[i] != 34 && command[i] != '\n') { // checking the third argument size with apostrophes
            command_size++;
            i++;
        }
        i++;
    } else {
        while (command[i] != 32 && command[i] != '\n' && command[i] != NULL) { // checking the third argument size
            command_size++;
            i++;
        }
    }

    char *third_argument = (char *)malloc(command_size * sizeof(char));
    memset(third_argument, (int)NULL, sizeof(third_argument));
    for (int j = 0; temp < i; j++, temp++) {// copying the third argument into a string
        third_argument[j] = command[temp];
        counter++;
    }

    while (command[i] == 32)// skipping to the next argument
        i++;

    third_commend_size = command_size;

    command_size = 0;

    if (command[i] == 34) {
        i++;
        while (command[i] != 34 && command[i] != '\n' &&
               command[i] != NULL) { // checking the fifth argument size with apostrophes
            command_size++;
            i++;
        }
        i++;
    } else {
        while (command[i] != 32 && command[i] != '\n' && command[i] != NULL) { // checking the fifth argument size
            command_size++;
            i++;
        }
    }

    char *fif_argument = (char *)malloc(command_size * sizeof(char));
    memset(fif_argument, (int)NULL, sizeof(fif_argument));
    for (int j = 0; temp < i; j++, temp++) {// copying the fifth argument into a string
        fif_argument[j] = command[temp];
        counter++;
    }

    fif_commend_size = command_size;

    while (command[i] != '\n' && command[i] != NULL) { // checking if there are more than 4 arguments
        if (command[i] != 32 && command[i] != '\0') {
            printf("Too Much Arguments");
            free(first_command);
            free(first_argument);
            free(second_argument);
            free(third_argument);
            free(fif_argument);
            return 0;
        }
        i++;
    }

    if (first_commend_size > 0)
        num_of_arg++;
    if (second_commend_size > 0)
        num_of_arg++;
    if (third_commend_size > 0)
        num_of_arg++;
    if (fif_commend_size > 0)
        num_of_arg++;

    pid_t pid = fork(); // FORK
    int status;
    if (pid < 0) {
        perror("fork failed");
        return 1;
    } else if (pid == 0) { // son
        if (strcmp(first_command, exit_command) == 0) // checking if the command is "exit_shell"
            exit(1);

        ExecCommand(command, first_command, first_argument, second_argument, third_argument, fif_argument, num_of_arg, list);
        exit(1);
    } else { // the father
        if (typ == 4) {
            saving_backround(command, &succces_count, first_argument, second_argument, third_argument, fif_argument, pid, index_jobs, Process);
            index_jobs++;
            signal(SIGCHLD, handler);




        } else waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) { // exec was a success, status 0 == success, status 1 == failure
            succces_count++;
            if (typ == 3)
                return 2;
        }
        if (strstr(command, exit_command) != NULL) { // exit_shell command
            return 1;
        } else return 0;
    }
}

LinekdList *aliasFunction(char *command, int *apo_count, LinekdList *list) {
    int command_size = 0;
    if (typ == 2) { // "alias ----- alone"
        AliasPrintList(list, &alias_active, &succces_count);
        succces_count++;
        return list;
    } else {
        int i = 0;
        while (command[i] == 32) // skipping 'space'
            i++;

        while (command[i] != 32) // skipping the command
            i++;

        while (command[i] == 32 || command[i] == 61 || command[i] == 39) // skipping 'space', '=', "''"
            i++;

        int temp = i;

        while (command[i] != 32 && command[i] != 61 && command[i] != '\n' && command[i] != NULL) { // checking the first argument size
            command_size++;
            i++;
        }

        char *first_command = (char *)malloc(command_size * sizeof(char));
        memset(first_command, (int)NULL, sizeof(first_command));

        for (int j = 0; j < command_size; j++, temp++) {// copying the first command into a string
            first_command[j] = command[temp];
        }
        if (typ == 0) { // "unalias"
            if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
                while (command[i] != '\n' && command[i] != NULL) { // checking if there are more than 1 arguments
                    if (command[i] != 32 && command[i] != '\0') {
                        printf("ERR");
                        return list;
                    }
                    i++;
                }
                unalias(list, first_command, &alias_active, &succces_count);
                free(first_command);
                return list;
            }
        }

        while (command[i] == 32) // skipping 'space'
            i++;

        if (command[i] != '=') { // skipping '='
            printf("ERROR");
            return list;
        } else {
            i++;
        }

        while (command[i] == 32) // skipping 'space'
            i++;

        if (command[i] != 39) { // skipping "'"
            printf("ERROR");
            return list;
        } else {
            i++;
        }

        command_size = 0;
        temp = i;

        while (command[i] != 39) { // checking the second argument size
            command_size++;
            i++;
        }

        char *second_command = (char *)malloc(command_size * sizeof(char));
        memset(second_command, (int)NULL, sizeof(second_command));

        for (int j = 0; j < command_size && command[temp] != '\n' && command[temp] != 39 && command[temp] != 34; j++, temp++) {// copying the second command into a string
            second_command[j] = command[temp];
        }
        i++;
        while (command[i] != '\n' && command[i] != '&' && command[i] != NULL) { // checking if there are more than 2 arguments
            if (command[i] != 32 && command[i] != '\0') {
                printf("Too Much Arguments");
                return list;
            }
            i++;
        }

        for (int j = 0; second_command[j] != '\0' && second_command[j] != '\n'; j++) {
            if (second_command[j] == 34)
                (*apo_count)++;
        }

        if (typ == 1) { // "alias"
            if (StringSearchSwiping(list, first_command, second_command, &alias_active) == 0) {
                alias(list, first_command, second_command, &alias_active);
                succces_count++;
                alias_active++;
                free(first_command);
                free(second_command);
                return list;
            } else {
                StringSearchSwiping(list, first_command, second_command, &alias_active);
                free(first_command);
                free(second_command);
                return list;
            }
        }
    }
}

Node *create_node(char *first_command, char *second_command) {
    Node *new_node = (Node *)malloc(sizeof(Node)); // creating a new Node
    if (!new_node) {
        perror("memory ERROR");
        free(new_node);
        exit(1);
    }
    new_node->first_command = strdup(first_command); // copying first command to the new Node
    if (!new_node->first_command) {
        perror("memory ERROR");
        free(new_node->first_command);
        free(new_node);
        exit(1);
    }
    new_node->second_command = strdup(second_command); // copying second command to the new Node
    if (!new_node->second_command) {
        perror("memory ERROR");
        free(new_node->second_command);
        free(new_node);
        exit(1);
    }
    new_node->key_command = strdup(first_command); // copying key command to the new Node
    if (!new_node->key_command) {
        perror("memory ERROR");
        free(new_node->key_command);
        free(new_node);
        exit(1);
    }
    new_node->next = NULL;
    return new_node;
}

void alias(LinekdList *list, char *first_command, char *second_command, int *alias_active) {
    Node *new_node = create_node(first_command, second_command); // creating a new Node with the two commands

    if (*alias_active == 0) { // if its the first Node
        list->head = new_node;
    } else {
        new_node->next = list->head;
        list->head = new_node;
    }
}

void unalias(LinekdList *list, char *key_command, int *alias_active, int *succces_count) {
    if (*alias_active == 0) {
        printf("ERR");
        return;
    }

    Node *temp = list->head;
    Node *prev = NULL;

    while (temp != NULL && strcmp(temp->key_command, key_command) != 0) {
        prev = temp;
        temp = temp->next;
    }

    if (temp == NULL) {
        printf("ERR");
        return;
    }

    if (prev == NULL) {
        list->head = temp->next;
    } else {
        prev->next = temp->next;
    }

    free(temp->first_command);
    free(temp->second_command);
    free(temp->key_command);
    free(temp);

    *alias_active = *alias_active - 1;
    *succces_count = *succces_count + 1;
}

void AliasPrintList(LinekdList *list, int *alias_active, int *succces_count) {
    if (*alias_active == 0) {
        printf("ERR");
        return;
    } else {
        Node *temp = list->head;
        while (temp != NULL) {
            printf("%s = '%s'", temp->first_command, temp->second_command);
            temp = temp->next;
        }
        *succces_count = *succces_count + 1;;
    }
}

char *StringSearch(LinekdList *list, char *command, int typ) {
    Node *current = list->head;
    while (current != NULL) {
        if (strcmp(current->key_command, command) == 0) {
            if (typ == 1)
                return current->key_command;
            if (typ == 2)
                return current->second_command;
        }
        current = current->next;
    }
    return "NOPE";
}

int StringSearchSwiping(LinekdList *list, char *first_commend, char *second_commend, int *alias_active) {
    int i = *alias_active;
    if (*alias_active != 0) {
        Node *current = list->head;
        for (int j = 0; j < i; j++) {
            if (strcmp(current->key_command, first_commend) == 0) {
                current->first_command = strdup(first_commend);
                current->second_command = strdup(second_commend);
                return 1;
            }
            current = current->next;
        }
    }
    return 0;
}

int SourceScriptReading(char *filename, int *script_lines, int *apo_count, LinekdList *list, LinekdListProcess *Process) {
    int i = 0;
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open file");
        return 0;
    }

    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        if (i != 0) {
            StringScanning(script_lines, apo_count, list, line, 1, index_jobs, Process);
            (*script_lines)++;
        }
        i++;
    }

    fclose(file);
}

void ExecCommand(char *command, char *first_command, char *first_argument, char *second_argument, char *third_argument, char *fif_argument, int num_of_arg, LinekdList *list) {
    if (num_of_arg == 0) {
        if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
            char *exec_start[] = {StringSearch(list, first_command, 2), NULL};
            execvp(exec_start[0], exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        } else {
            char *exec_start[] = {first_command, NULL};
            execvp(exec_start[0], NULL);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        }
    }

    if (num_of_arg == 1) {
        if (strcmp(first_command, "echo") == 0)
            remove_quotes(first_argument);
        if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
            char *exec_start[] = {StringSearch(list, first_command, 2), first_argument, NULL};
            execvp(exec_start[0], exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        } else {
            char *exec_start[] = {first_command, first_argument, NULL};
            execvp(first_command, exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        }
    }
    if (num_of_arg == 2) {
        if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
            char *exec_start[] = {StringSearch(list, first_command, 2), first_argument, second_argument, NULL};
            execvp(exec_start[0], exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        } else {
            char *exec_start[] = {first_command, first_argument, second_argument, NULL};
            execvp(first_command, exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        }
    }
    if (num_of_arg == 3) {
        if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
            char *exec_start[] = {StringSearch(list, first_command, 2), first_argument, second_argument, third_argument, NULL};
            execvp(exec_start[0], exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        } else {
            char *exec_start[] = {first_command, first_argument, second_argument, third_argument, NULL};
            execvp(first_command, exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        }
    }
    if (num_of_arg == 4) {
        if (strcmp(StringSearch(list, first_command, 1), first_command) == 0) {
            char *exec_start[] = {StringSearch(list, first_command, 2), first_argument, second_argument, third_argument, fif_argument, NULL};
            execvp(exec_start[0], exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        } else {
            char *exec_start[] = {first_command, first_argument, second_argument, third_argument, fif_argument, NULL};
            execvp(first_command, exec_start);
            perror("exec failed");
            freeall(command, first_command, first_argument, second_argument, third_argument, fif_argument);
            exit(1);
        }
    }
}

int divide_ump(int ump_count, int sr_count, char *command, int *script_lines, int *apo_count, LinekdList *list, int typ, LinekdListProcess *Process) {
    int command_size = 0, counter = 0;

    for (int i = 0; command[i] != '&' && command[i] != '\n' && command[i] != NULL && command[i] != '|' || sr_count > 0 && ump_count > 0; i++) {
        int typ_up = 0, typ_up2 = 0;

        int temp = i;

        while (command[i] != '&' && command[i] != '\n' && command[i] != NULL && command[i] != '|') { // checking the command size
            command_size++;
            i++;
        }

        if (command[i] == '&')
            typ_up = 1;
        else if (command[i] == '|')
            typ_up = 2;

        char *first_command = (char *)malloc(command_size * sizeof(char));

        memset(first_command, (int)NULL, sizeof(first_command));

        for (int j = 0; temp < i; j++, temp++) {// copying the command into a string
            first_command[j] = command[temp];
            counter++;
        }

        int s = StringScanning(script_lines, apo_count, list, first_command, 3, index_jobs, Process);

        if (typ_up == 1)
            ump_count = ump_count - 2;
        if (typ_up == 2)
            sr_count = sr_count - 2;

        while (command[i] == '&' || command[i] == '|') // skipping && and ||
            i++;

        temp = i;
        command_size = 0;

        while (command[i] != '&' && command[i] != '\n' && command[i] != NULL && command[i] != '|') { // checking the command size
            command_size++;
            i++;
        }
        if ( typ==4){
            if(command[i+1] != '&')
            command_size++;
            }
        if (command[i] == '&')
            typ_up2 = 1;
        else if (command[i] == '|')
            typ_up2 = 2;

        char *second_command = (char *)malloc(command_size * sizeof(char));

        memset(second_command, (int)NULL, sizeof(first_command));

        for (int j = 0; temp < i; j++, temp++) {// copying the command into a string
            second_command[j] = command[temp];
            counter++;
        }

        if (typ_up == 1) {
            ump_count = ump_count - 2;
            if (s == 2)
                if ( typ==4){
                    if(command[i+1] != '&'){
                        s = StringScanning(script_lines, apo_count, list, second_command, 4, index_jobs, Process);
                    }
                }else
                s = StringScanning(script_lines, apo_count, list, second_command, 3, index_jobs, Process);
            else return 0;
        }
        if (typ_up == 2) {
            sr_count = sr_count - 2;
            if (s == 0)
                if ( typ==4){
                    if(command[i+1] != '&'){
                        s = StringScanning(script_lines, apo_count, list, second_command, 4, index_jobs, Process);
                    }
                }else
                s = StringScanning(script_lines, apo_count, list, second_command, 3, index_jobs, Process);
            else return 0;
        }

        while (command[i] == '&' || command[i] == '|') // skipping &&
            i++;
        temp = i;
        command_size = 0;

        while (command[i] != '&' && command[i] != '\n' && command[i] != NULL && command[i] != '|') { // checking the command size
            command_size++;
            i++;
        }

        if (command[i] == '&')
            typ_up = 1;
        else if (command[i] == '|')
            typ_up = 2;

        char *third_command = (char *)malloc(command_size * sizeof(char));

        memset(third_command, (int)NULL, sizeof(first_command));

        for (int j = 0; temp < i; j++, temp++) {// copying the command into a string
            third_command[j] = command[temp];
            counter++;
        }

        if (command_size != 0) {
            if (typ_up2 == 1) {
                ump_count = ump_count - 2;
                if (s == 2)
                    if ( typ==4){
                        if(command[i+1] != '&'){
                            s = StringScanning(script_lines, apo_count, list, third_command, 4, index_jobs, Process);
                        }
                    }else
                    s = StringScanning(script_lines, apo_count, list, third_command, 3, index_jobs, Process);
                else return 0;
            }
            if (typ_up2 == 2) {
                sr_count = sr_count - 2;
                if (s == 0)
                    if ( typ==4){
                        if(command[i+1] != '&'){
                            s = StringScanning(script_lines, apo_count, list, third_command, 4, index_jobs, Process);
                        }
                    }else
                    s = StringScanning(script_lines, apo_count, list, third_command, 3, index_jobs, Process);
                return 0;
            }
        }

        while (command[i] == '&' || command[i] == '|') // skipping &&
            i++;
        temp = i;
        command_size = 0;

        while (command[i] != '&' && command[i] != '\n' && command[i] != NULL && command[i] != '|') { // checking the command size
            command_size++;
            i++;
        }
        if (command[i] == '&')
            typ_up2 = 1;
        if (command[i] == '|')
            typ_up2 = 2;

        char *fif_command = (char *)malloc(command_size * sizeof(char));

        memset(fif_command, (int)NULL, sizeof(first_command));

        for (int j = 0; temp < i; j++, temp++) {// copying the command into a string
            fif_command[j] = command[temp];
            counter++;
        }

        if (command_size != 0) {
            if (typ_up == 1) {
                ump_count = ump_count - 2;
                if (s == 2)
                    if ( typ==4){
                        if(command[i+1] != '&'){
                            s = StringScanning(script_lines, apo_count, list, fif_command, 4, index_jobs, Process);
                        }
                    }else
                    s = StringScanning(script_lines, apo_count, list, fif_command, 3, index_jobs, Process);
                else return 0;
            }
            if (typ_up == 2) {
                sr_count = sr_count - 2;
                if (s == 0)
                    if ( typ==4){
                        if(command[i+1] != '&'){
                            s = StringScanning(script_lines, apo_count, list, fif_command, 4, index_jobs, Process);
                        }
                    }else
                    s = StringScanning(script_lines, apo_count, list, fif_command, 3, index_jobs, Process);
                else return 0;
            }
        }
    }
    return 0;
}

void saving_backround(char *command, int *sucecs_count, char *first_arg, char *second_arg, char *thiord_arg, char *fif_arg, pid_t pid, int index, LinekdListProcess *Process) {
    ProcessNode *new_node = (ProcessNode *)malloc(sizeof(ProcessNode));
    if (!new_node) {
        perror("Failed to allocate memory");
        exit(EXIT_FAILURE);
    }
    int i = 0;
    for (; command[i] != '\n'&&command[i]!=NULL; i++);
    command[i +2] = '&';

    new_node->name = strdup(command);
    new_node->index = index;
    new_node->pid = pid;
    new_node->next = NULL;
    if (Process->head == NULL) { // if it's the first Node
        Process->head = new_node;
    } else {
        new_node->next = Process->head;
        Process->head = new_node;
    }

}

void remove_process(LinekdListProcess *Process,pid_t pid) {
    ProcessNode *temp = Process->head;
    ProcessNode *prev = NULL;
    while (temp != NULL) {
        if (temp->pid == pid) {
            if (prev == NULL) { // if the node to be removed is the head
                Process->head = temp->next;
            } else { // if the node to be removed is in the middle or end
                prev->next = temp->next;
            }
            free(temp->name); // Free the allocated name
            free(temp); // Free the node
            return; // Exit the function once the node is removed
        }
        prev = temp;
        temp = temp->next;}}



void print_process_list(LinekdListProcess *Process) {
    ProcessNode *current = Process->head;

    while (current != NULL) {
        printf("[%d]  %s&\n", current->index, current->name);
        current = current->next;
    }
}

void handleErrorRedirection(char *input) {
    char *redirPosition = strstr(input, "2>");
    if (redirPosition != NULL) {
        size_t commandLength = redirPosition - input;
        char command[commandLength + 1];
        strncpy(command, input, commandLength);
        command[commandLength] = '\0';

        char *filename = redirPosition + 2;
        while (*filename == ' ') filename++;

        int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            perror("Failed to open the file");
            return;
        }

        int saved_stderr = dup(STDERR_FILENO);
        if (saved_stderr < 0) {
            perror("Failed to save stderr");
            close(fd);
            return;
        }

        if (dup2(fd, STDERR_FILENO) < 0) {
            perror("Failed to redirect stderr");
            close(fd);
            return;
        }
        close(fd);

        if (input[0] == '(' && redirPosition > input + 2) {
            size_t commandLength = redirPosition - input - 1;
            char commands[commandLength + 1];
            strncpy(commands, input + 1, commandLength - 1);
            commands[commandLength - 1] = '\0';

            char *andOperator = strstr(commands, "&&");
            if (andOperator != NULL) {
                *andOperator = '\0';
                char *command1 = commands;
                char *command2 = andOperator + 2;

                while (*command2 == ' ') command2++;

                if (system(command1) == 0) {
                    system(command2);
                }
            } else {
                system(commands);
            }
        } else {
            size_t commandLength = redirPosition - input;
            char command[commandLength + 1];
            strncpy(command, input, commandLength);
            command[commandLength] = '\0';
            system(command);
        }

        if (dup2(saved_stderr, STDERR_FILENO) < 0) {
            perror("Failed to restore stderr");
        }
        close(saved_stderr);
    }
}

void freeall(char *command, char *first_command, char *first_argument, char *second_argument, char *third_argument, char *fif_argument) {
    free(first_command);
    free(first_argument);
    free(second_argument);
    free(third_argument);
    free(fif_argument);
    free(command);
}

void remove_quotes(char *input) {
    if (input == NULL) {
        return;
    }

    char *src = input;
    char *dest = input;

    while (*src != '\0') {
        if (*src != '"' && *src != '\'') {
            *dest++ = *src;
        }
        src++;
    }
    *dest = '\0';
}

void handler(int num) {
    pid_t pid;

    while ((pid = waitpid(-1, NULL, WNOHANG)) > 0){
        remove_process(Process,pid);
    }

}
