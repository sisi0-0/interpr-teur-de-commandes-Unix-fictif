#include "necessaryBib.h"
#include "cmdInter.h"


#define LIMIT_PROMPT 30


char * prompt(int, char **);
int recup_line(set_word *);

int traitement_cmdInter(char **arg,int nb);
int traitement_cmdExtern(set_word *cmd);

int stop=1;
int vr=0;
//int fils=0;


int main (void){
    repCourant = construirePath();
    rl_outstream = stderr;
    

    struct sigaction sa;
    memset(&sa,0,sizeof(struct sigaction));
    sa.sa_handler=SIG_IGN;

    // jsh ignore les signal suivants
    sigaction(SIGINT,&sa,NULL);
    sigaction(SIGTERM,&sa,NULL);
    sigaction(SIGTTIN,&sa,NULL);
    sigaction(SIGQUIT,&sa,NULL);
    sigaction(SIGTTOU,&sa,NULL);
    sigaction(SIGTSTP,&sa,NULL);

    do {
        rl_outstream = stderr;
        char *s=prompt(0,NULL);
        char *line = readline(s);
        free(s);
        if(line !=NULL){
            if(strlen(line)>0){
                //cons_index crée une structure qui contient deux champs 
            // champs size de type int qui indique la taille du tableau names
            // champs names de type char ** qui est un tableau qui contient 
            // qui contient tous les mots extrait de chaine
                set_word *cmd=cons_index(line);
            // recup_line traite la commande recu puis retourne
            // puis retourne la valeur de retour de la commande traité 
            // qui est ensuite enregistrer dans un structure de type lastRV
            // qui permet d'enregistrer la derniere valeur de retour de la commande.
             
                free(line);

               
                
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
    // si on veut utiliser memecpy il faut que les deux zone soient alloué
    //memcpy(res, "\001", sizeof(char));
    sprintf(res,"\001");
    char couleur[20];

    sprintf(couleur,"\033[33m[%d]", jobs );
    strcat(res,couleur);
    //printf("test1:%s?\n",res);
    char prompt[LIMIT_PROMPT];
    prompt[0]='\0';

    if(strlen(repCourant)>=LIMIT_PROMPT){
        sprintf(prompt, "%s", "...");
        strcat(prompt, repCourant+(strlen(repCourant)-20));
    } else strcat(prompt, repCourant);
    //printf("promp val :%s\n",prompt);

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

    /*if(estCommandeInter(cmd->names[0])){
        return traitement_cmdInter(cmd->names, cmd->nbr);
    } else {
        return traitement_cmdExtern(cmd);
    }*/

     if(estCommandeInter(cmd->names[0])){
                    vr=traitement_cmdInter(cmd->names,cmd->nbr);
                }else{
                    //creer un processus fils si c'est une commande externe 
                    if(fork()==0){
                        vr=traitement_cmdExtern(cmd);  
                        free_index(cmd); 
                        break;                 
                    }else{ //procesus pere
                        int status=0;
                        wait(&status);
                        int fils_vr=WEXITSTATUS(status);
                        vr=fils_vr;
                    }
                }


}

// permet d'appeler les commandes internes



int traitement_cmdInter(char **arg, int nb){

    if (strcmp(arg[0],"cd")==0){
        //soucis dans la commande cd
        // change le repCourant mais pas correctement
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
int traitement_cmdExtern(set_word *cmd){
   // processus fils
    //fils=1;
    execvp(cmd->names[0],cmd->names);
    perror(cmd->names[0]);
    return 1;
   
}
int pos_caractère_special(set_word *cmd){
    for(size_t i=0;i<cmd->nbr;i++){
        if(strcmp(cmd->names[i],">")==0 ||
         strcmp(cmd->names[i],"<")==0 ||
         strcmp(cmd->names[i],">|")==0 ||
         strcmp(cmd->names[i],">>")==0 ||
         strcmp(cmd->names[i],"2>")==0 ||
         strcmp(cmd->names[i],"2>|")==0 ||
         strcmp(cmd->names[i],"2>>")==0 ||
         strcmp(cmd->names[i],"|")==0 ||
         strcmp(cmd->names[i],"&")==0
         ){
            return i;
         }

    }
    // s'il n'existe pas de caractère special
    return cmd->nbr;
}