#include <necessaryBib.h>
#include <stdbool.h>

#define LIMIT_PROMPT 30

void prompt(int, char *, char const **);
bool isCmdIntern(char const *cmd);


int main (int argc, char const **argv){

    char *path = getenv("PWD");
    pid_t pid;
    switch (argc){
    case 2:
        if (fork()==0){
            if (!isCmdIntern(argv[1])){
                prompt(0, path, argv);
                execlp(argv[1], argv[1],NULL);
            }
            perror("command externe 2 arg");
            exit(1);
        }
        break;
    case 3 : 
        if((pid=(fork()==0))){
            if (!isCmdIntern(argv[1])){
                prompt(0, path, argv);
                execlp(argv[1], argv[1], argv[2], NULL);
            }
            perror("command externe 2 arg");
            exit(1);
        }
        break;
    default:
        printf("pas assez d'argument");
        exit(1);
        break;
    }

    waitpid(pid, NULL,0);

    //char *path = "coucou/lolo/trop/trop/long/pas/facile";
    prompt(0, path, NULL);
    return 0;
  
}

// l'affichage des lignes de commande et de leur execution

void prompt(int jobs, char *path, char const **cmd){
   // rl_outstream = stderr;
    char *res = malloc(sizeof(char)*100 /*MAX_PATH*/);
    strcat(res, "\001");
    sprintf(res,"\033[32m[%d]\033[00m ", jobs );
    char prompt[LIMIT_PROMPT];

    if(strlen(path)>=LIMIT_PROMPT){
        sprintf(prompt, "%s", "...");
        strcat(prompt, path+(strlen(path)-20));
    } else strcat(prompt, path);

    char *tmp = malloc(sizeof(char)*100 /*MAX_PATH*/);
    sprintf(tmp, "\033[36m %s\033[00m", prompt);
    strcat(res, tmp);
    if(cmd !=NULL){
        char const *c = (cmd[2]==NULL)? "" : cmd[2];
        sprintf(tmp, "\033[33m$ %s\033[00m %s\n", cmd[1], c);
    } else {
        sprintf(tmp, "\033[33m$ \033[00m");
    }
    strcat(res, tmp);
    free(tmp);

    strcat(res, "\002");
    printf("%s \n", res);
    free(res);
}

// vérifie si la commande passer en argument 
//      fait partie des commande interne ou non
bool isCmdIntern(char const *cmd){
    return strcmp("cd", cmd)==0 || strcmp("pwd", cmd)==0 
    || strcmp("exit", cmd)==0 || strcmp("?", cmd)==0;
}

