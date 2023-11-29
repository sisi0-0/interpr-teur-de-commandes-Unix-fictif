#include "necessaryBib.h"
#include "cmdInter.h"

#define LIMIT_PROMPT 30


char * prompt(int, char **);
int recup_line(set_word *);

int traitement_cmdInter(char **arg,int nb);
int traitement_cmdExtern(char **arg);

int stop=1;
int vr=0;

int main (void){
    repCourant = construirePath();
    rl_outstream = stderr;

    // jsh ignore les signal suivants
    signal(SIGINT,NULL);
    signal(SIGTERM,NULL);
    signal(SIGTTIN,NULL);
    signal(SIGQUIT,NULL);
    signal(SIGTTOU,NULL);
    signal(SIGTSTP,NULL);

    /* la boucle qui permet de faire tourner le programme
     jusqu'à ça condition d'arrêt*/
    do {
        rl_outstream = stderr;
        char *s=prompt(0,NULL);
        char *line = readline(s);
        free(s);
        if(line !=NULL){
            if(strlen(line)>0){
                set_word *cmd=cons_index(line);
                free(line);

                if(estCommandeInter(cmd->names[0])){
                    vr=traitement_cmdInter(cmd->names,cmd->nbr);
                }else{
                    if(fork()==0){
                        vr=traitement_cmdExtern(cmd->names);  
                        free_index(cmd); 
                        break;                 
                    }else{
                        int status=0;
                        wait(&status);
                        int fils_vr=WEXITSTATUS(status);
                        vr=fils_vr;
                    }
                }
                
                free_index(cmd);
            }
        }else{
            break;
        }
   
    } while (stop!=0);
    free(repCourant);
    free(precRepTravail);

    return vr;
  
}

// l'affichage des lignes de commande et de leur execution

char *prompt(int jobs, char **cmd){
    char *res = malloc(sizeof(char)*PATH_MAX);
    sprintf(res,"\001");
    char couleur[20];

    sprintf(couleur,"\033[33m[%d]", jobs );
    strcat(res,couleur);
    char prompt[LIMIT_PROMPT];
    prompt[0]='\0';

    if(strlen(repCourant)>=LIMIT_PROMPT){
        sprintf(prompt, "%s", "...");
        strcat(prompt, repCourant+(strlen(repCourant)-20));
    } else strcat(prompt, repCourant);

    char *tmp = malloc(sizeof(char)*PATH_MAX);
    sprintf(tmp, "\033[36m%s\033[00m", prompt);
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
int recup_line(set_word *cmd){

    if(estCommandeInter(cmd->names[0])){
        return traitement_cmdInter(cmd->names, cmd->nbr);
    } else {
        return traitement_cmdExtern(cmd->names);
    }
}

// permet d'appeler les commandes internes

int traitement_cmdInter(char **arg, int nb){

    if (strcmp(arg[0],"cd")==0){
        return cd(arg[1]);
       
    }
    else if (strcmp(arg[0],"pwd")==0){
        return pwd();
    }else if (strcmp(arg[0],"?")==0){
        printf("%d\n",vr);
        return 0;
    }
    else if (strcmp(arg[0],"exit")==0){
        stop=0;
        if(arg[1]==NULL){
            return vr;
        }else{
            return myexit(arg[1]);
        }
        
    }else{
        return 1;
    }
    
}
//sert au traitement des fonction externe
int traitement_cmdExtern(char **arg){
    execvp(arg[0],arg);
    perror(arg[0]);
    return 1;
   
}