#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#define LIMIT_PROMPT 30


char * prompt(int, char **);
int recup_line(set_word *);

int traitement_cmdInter(char **arg,int nb);
int traitement_cmdExtern(char **arg);
int recupchiffre(char *str);

static int stop=1;
static int vr=0;

int main (void){
    repCourant = construirePath();
    rl_outstream = stderr;
	initGlobalJob(); 
    // ajout job test
    set_word *test = cons_index("test1");
    pid_t pid = 123;
    add_Job(test, pid);
    printf("dernier num jsh: %d\n", globalJobs->dernier->nb);
    test = cons_index("test lulu");
    pid = 456;
    add_Job(test,pid);
        printf("dernier num jsh: %d\n", globalJobs->dernier->nb);
    pid =789;
    test = cons_index("test liii");
    add_Job(test, pid);
        printf("dernier num jsh: %d\n", globalJobs->dernier->nb);

    //free_index(test);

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
          	    vr= recup_line(cmd);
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
		return traitement_cmdInter(cmd->names,cmd->nbr);
	}
	int pipefd[2];
	if(pipe(pipefd)==-1){
		perror("pipe : ");
		exit(1);
	}
	if((fork())==0){
		close(pipefd[0]);
		pid_t pid = getgid();
		write(pipefd[1], &pid, sizeof(pid_t));
		close(pipefd[1]);

		vr=traitement_cmdExtern(cmd->names);  
		free_index(cmd); 
		return vr;                 
	}else{
		close(pipefd[1]);
		int pidFils;
		read(pipefd[0], &pidFils, sizeof(pid_t));
		close(pipefd[0]);

		printf("pid recu %d\n",pidFils );
        if (strcmp(cmd->names[cmd->nbr-1], "&")==0){
            add_Job(cmd, pidFils);
        }
        
		int status=0;
		wait(&status);
		int fils_vr=WEXITSTATUS(status);
		vr=fils_vr;

	}
	return 0;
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
	} else if(strcmp(arg[0],"jobs")==0){
		if(nb == 2){
            int num = recupchiffre(arg[1]);
			return myjobs(num, NULL);
		}
		return myjobs(0, NULL);
	} else if(strcmp(arg[0],"kill")==0){
		switch (nb){
		case 2:
			if(*arg[1]=='%'){
                int num = recupchiffre(arg[1]);
                return mykill(num, SIGTERM);
            } else return mykill(atoi(arg[1]), SIGTERM);
        
		case 3:
			if(*arg[2]=='%'){
                int num = recupchiffre(arg[2]);
				return mykill(num, atoi(arg[1]));
			} else {
				return mykill(atoi(arg[2]), atoi(arg[1])*-1);
			}
		}
    }else{
        return 1;
    }
    return 0;
}
//sert au traitement des fonction externe
int traitement_cmdExtern(char **arg){
    execvp(arg[0],arg);
    perror(arg[0]);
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