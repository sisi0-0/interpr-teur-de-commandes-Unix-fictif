#include "necessaryBib.h"
#include <readline/readline.h>
#include <readline/history.h>
#include "cmdInter.h"

#define LIMIT_PROMPT 30

char * prompt(int, char **);
void recup_line(set_word *);

void traitement_cmdInter(char **arg,int nb);
void traitement_cmdExtern(char **arg);

int stop=1;

int main (void){
    repCourant = construirePath();
    rl_outstream = stderr;
    set_word * cmd=malloc(sizeof(set_word));

    do {
        char *line = readline(prompt(0,NULL));
        cmd=cons_index(line);
        recup_line(cmd);
        free(line);
    } while (stop!=0);

    return 0;
  
}

// l'affichage des lignes de commande et de leur execution

char *prompt(int jobs, char **cmd){
    char *res = malloc(sizeof(char)*PATH_MAX);
    memcpy(res, "\001", sizeof(char));
    sprintf(res,"\033[33m[%d] ", jobs );
    char prompt[LIMIT_PROMPT];

    if(strlen(repCourant)>=LIMIT_PROMPT){
        sprintf(prompt, "%s", "...");
        strcat(prompt, repCourant+(strlen(repCourant)-20));
    } else strcat(prompt, repCourant);

    char *tmp = malloc(sizeof(char)*PATH_MAX);
    sprintf(tmp, "\033[36m %s\033[00m", prompt);
    strcat(res, tmp);
    if(cmd !=NULL){
        char const *c = (cmd[2]==NULL)? "" : cmd[2];
        sprintf(tmp, "\033[00m$ %s %s", cmd[1], c);
    } else {
        sprintf(tmp, "$ ");
    }
    strcat(res, tmp);
    free(tmp);

    strcat(res, "\002");
    return res;
    
}

// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
void recup_line(set_word *cmd){

    if(estCommandeInter(cmd->names[0])){
        traitement_cmdInter(cmd->names, cmd->nbr);
    } else {
        traitement_cmdExtern(cmd->names);
        wait(NULL);
    }

}

// permet d'appeler les commandes internes

void traitement_cmdInter(char **arg, int nb){
    if (strcmp(arg[0],"cd")==0){
        //soucis dans la commande cd
        // change le repCourant mais pas correctement
        if(arg[1]!=NULL) cd(arg[1]);
        else cd("");
       
    }
    else if (strcmp(arg[0],"pwd")==0) pwd();
    else if (strcmp(arg[0],"?")==0){
        if(fork()==0){
            // en attente de la fonction
            exit(0);
        }
    }
    else if (strcmp(arg[0],"exit")==0){
        if(fork()==0){
            // en attente de la fonction
            exit(0);
        }
        stop=0;
    }
    
}
//sert au traitement des fonction externe
void traitement_cmdExtern(char **arg){
   // pid_t pid;
   if(fork()==0){
        execvp(arg[0],arg);
        perror("command externe");
        exit(1);
   }
}