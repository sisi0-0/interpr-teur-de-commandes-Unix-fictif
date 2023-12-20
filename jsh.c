#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(set_word *);
int recupchiffre(char * str);
char * chaine( set_word *cmd);
int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd);
int est_commnde_fg(set_word *cmd);

static int stop=1;
static int vr=0;

int main(void) {
	//initialiser le repertoire du travail 
	repCourant = construirePath();
	// initialiser la liste de job 
	initGlobalJob(); 

	struct sigaction sa;
	memset(&sa, 0, sizeof(struct sigaction));
	sa.sa_handler = SIG_IGN;
	// jsh ignore les signal suivants
	sigaction(SIGINT, &sa, NULL);
	sigaction(SIGTERM, &sa, NULL);
	sigaction(SIGTTIN, &sa, NULL);
	sigaction(SIGQUIT, &sa, NULL);
	sigaction(SIGTTOU, &sa, NULL);
	sigaction(SIGTSTP, &sa, NULL);

    /* la boucle qui permet de faire tourner le programme
     jusqu'à ça condition d'arrêt*/
    do {
        rl_outstream = stderr;
        char *s=prompt(0,NULL);
        //recupEtat();
        
        char *line = readline(s);
        free(s);
        if(line !=NULL){
            if(strlen(line)>0){
                set_word *cmd=cons_index(line);
                free(line);
                vr = recup_line(cmd);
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

	char* tmp = malloc(sizeof(char) * PATH_MAX);
	sprintf(tmp, "\033[36m%s\033[00m", prompt);
	strcat(res, tmp);
	if (cmd != NULL) {
		char const* c = (cmd[2] == NULL) ? "" : cmd[2];
		sprintf(tmp, "\033[00m$ %s %s", cmd[1], c);
		}
	else {
		sprintf(tmp, "$ ");
		}
	strcat(res, tmp);
	free(tmp);

	strcat(res, "\002");
	return res;

}

int est_commnde_fg(set_word *cmd){
	if(strcmp(cmd->names[cmd->nbr-2],"&")==0){
		return 1;
	}
	return 0;
}

// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
int recup_line(set_word *cmd){
    if(estCommandeInter(cmd->names[0])){
        vr=traitement_cmdInter(cmd->names,cmd->nbr);
    }else{
        pid_t pidFils=0;
        if((pidFils=fork())==0){
            vr=traitement_cmdExtern(cmd);  
            free_index(cmd);                  
        }else{
            int status=0;

            add_Job(chaine(cmd), pidFils);
            wait(&status);
            int fils_vr=WEXITSTATUS(status);
            vr=fils_vr;
        }
    }
    return vr;
                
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
            return myexit(vr , &stop);
        }
        
    } else if(strcmp(arg[0],"jobs")==0){
		if(nb == 2){
			return myjobs(*arg[1]+1, NULL);
		}
		return myjobs(0, NULL);
	} else if(strcmp(arg[0],"kill")==0){
		switch (nb){
		case 2:
			if(*arg[1]=='%'){
                int num = recupchiffre(arg[1]);
                return mykill(num, SIGTERM);
            }
			else return mykill(atoi(arg[1]), SIGTERM);
		case 3:
			if(*arg[2]=='%'){
                int num = recupchiffre(arg[2]);
				return mykill(num, atoi(arg[1])*-1);
			} else {
				return mykill(atoi(arg[2]), atoi(arg[1])*-1);
			}
        }
    }else return 1;
    return 0;
}
//sert au traitement des fonction externe
int traitement_cmdExtern(set_word * cmd){
    execvp(cmd->names[0],cmd->names);
    perror(cmd->names[0]);
    return 1;
   
}

int recupchiffre(char * str){
    char digits[strlen(str)];
    int j = 0, i=0;
    for (; i < strlen(str); i++) {
        if (isdigit(str[i])) {
            digits[j] = str[i];
            j++;
        }
    }
    digits[j] = '\0';

    return atoi(digits);
    
}
char * chaine( set_word *cmd){    
    int total_length = 0;
    for (int i = 0; i < cmd->nbr; i++) {
        total_length += strlen(cmd->names[i]);
    }
    char* result = (char*)malloc(total_length + 1);
    result[0] = '\0';
    for (int i = 0; i < cmd->nbr; i++) {
        strcat(result, cmd->names[i]);
        strcat(result, " ");
    }
    return result;
}