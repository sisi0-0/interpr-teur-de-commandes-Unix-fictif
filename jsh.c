#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(char  *);
int recupchiffre(char * str);
int recup_redirected(set_word* cmd);
char * chaine( set_word *cmd);
int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd);
int est_commnde_fg(set_word *cmd);
int isRedirected(set_word* cmd);
int redirect(char redir,set_word* cmd,int index);
int pos_caractère_special(set_word *cmd);

static int stop=0;
static int vr=0;

int main(void) {
	//initialiser le repertoire du travail 
	repCourant = construirePath();
	// initialiser la liste de job 
	//initGlobalJob(); 
    // ajout job test
	/*printf("debut\n");
	set_word *test = cons_index("test1");
    pid_t pid = 123;
	printf("je suis la \n");
    add_Job(test, pid);
	free_index(test);
	*/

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

	
	do {

			rl_outstream = stderr;
			//printf("je suis avant recuEtat\n");
			recupEtat();
			//printf("je suis avant afficheJobs\n");
			affiche_Jobs();
			char* s = prompt(0, NULL);	
			char* line = readline(s);
			free(s);
			add_history(line);
			if (line != NULL) {
				if (strlen(line) > 0) {
					vr=recup_line(line);
					//printf("retourner du recupline\n");
				}
			}
			else {
				myexit(0,&stop);
			}
			free(line);
		
		} while (!stop);
		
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
	//printf("le nbr de cmd %d\n",cmd->nbr);
	if(strcmp(cmd->names[cmd->nbr-1],"&")==0){
		return 1;
	}
	return 0;
}


// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
int recup_line(char * line) {
	int v;
	set_word * cmd=cons_index(line);
	v = pos_caractère_special(cmd);
    if(v==(cmd -> nbr)){
		if (estCommandeInter(cmd->names[0])) {
			v= traitement_cmdInter(cmd->names, cmd->nbr);
		}
		else {
			int bg=0;
			if((bg=est_commnde_fg(cmd))){
				free(cmd->names[cmd->nbr]);
				cmd->names[cmd->nbr-1]=NULL;
				cmd->nbr--;
			}
			//creer un processus fils si c'est une commande externe 
			int r;
			if ((r=fork()) == 0) {
				v = traitement_cmdExtern(cmd);
				free_index(cmd);
				exit(v);
			}
			else { //procesus pere
				int status = 0;
				if(!bg){
					waitpid(r,&status,0);
					int fils_vr = WEXITSTATUS(status);
					v= fils_vr;
				}else{
					add_Job(cmd,r);
					v=0;
				}
			}
		}
	} else {
		v=isRedirected(cmd);
	}
	free_index(cmd);
	return v;

 
}

int recup_redirected(set_word* cmd){
    int v;
	if (estCommandeInter(cmd->names[0])) {
	  v= traitement_cmdInter(cmd->names, cmd->nbr);
	}
	else {
	                int bg=0;
                        if((bg=est_commnde_fg(cmd))){
                                free(cmd->names[cmd->nbr]);
                                cmd->names[cmd->nbr-1]=NULL;
                                cmd->nbr--;
                        }

	                int r;
                        if ((r=fork()) == 0) {
                                v = traitement_cmdExtern(cmd);
                                free_index(cmd);
                                exit(v);
                        }
                        else { //procesus pere                                                                                                                                                                                                                 
                                int status = 0;
                                if(!bg){
                                        waitpid(r,&status,0);
                                        int fils_vr = WEXITSTATUS(status);
                                        v= fils_vr;
                                }else{
                                        add_Job(cmd,r);
					v=0;
                                }
                        }
	}
    free_index(cmd);
    exit (v);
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
        int v=(arg[1]==NULL)?vr:atoi(arg[1]);
		//printf("valeur v %d\n",v);
		return myexit(v,&stop);
        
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

int pos_caractère_special(set_word* cmd) {
     for (size_t i = 0;i < (cmd->nbr)-1;i++) {
		if (strcmp(cmd->names[i], ">") == 0 ||
			strcmp(cmd->names[i], "<") == 0 ||
			strcmp(cmd->names[i], ">|") == 0 ||
			strcmp(cmd->names[i], ">>") == 0 ||
			strcmp(cmd->names[i], "2>") == 0 ||
			strcmp(cmd->names[i], "2>|") == 0 ||
			strcmp(cmd->names[i], "2>>") == 0 ||
			strcmp(cmd->names[i], "|") == 0 ||
			strcmp(cmd->names[i], "&") == 0
			) 
		{
			return i;
		}

	}
	// s'il n'existe pas de caractère special
	return cmd->nbr;
}

int isRedirected(set_word* cmd){
    for(int i=0;i<(cmd -> nbr)-1;++i){
		if(!strcmp("<",cmd -> names[i])){
	            return redirect('a',cmd,i);
	        }
	        if(!strcmp(">",cmd -> names[i])){
	            return redirect('b',cmd,i);
	        }
	        if(!strcmp(">|",cmd -> names[i])){
	            return redirect('c',cmd,i);
	        }
	        if(!strcmp(">>",cmd -> names[i])){
	            return redirect('d',cmd,i);
	        }
	        if(!strcmp("2>",cmd -> names[i])){
	            return redirect('e',cmd,i);
	        }
	        if(!strcmp("2>|",cmd -> names[i])){
	            return redirect('f',cmd,i);
	        }
	        if(!strcmp("2>>",cmd -> names[i])){
	            return redirect('g',cmd,i);
		}
    }
    return 1;
}

int redirect(char redir,set_word* cmd,int index){
    int fd=0;
    pid_t p = fork();
    int status;
    switch(p){
        case -1: return 1;break;
        case 0: switch(redir){
                    case 'a':fd=open(cmd->names[index+1],'r');
                             if(fd>0){
                                 dup2(fd,0);
				 exit(recup_redirected(truncSet(cmd,index)));
			     }
                             break;
                    case 'b':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_RDWR);
                             if(fd>0){
                                 dup2(fd,1);
				 exit(recup_line(toString(truncSet(cmd,index))));
                             }
                             break;
                    case 'c':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_TRUNC|O_RDWR);
                             if(fd>0){
                                 dup2(fd,1);
				 exit(recup_redirected(truncSet(cmd,index)));
                             }
                             break;
                    case 'd':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_APPEND|O_RDWR);
                             if(fd>0){
                                 dup2(fd,1);
                                 exit(recup_redirected(truncSet(cmd,index-1)));
                             }
                             break;
                    case 'e':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_RDWR);
                             if(fd>0){
                                 dup2(fd,2);
                                 exit(recup_redirected(truncSet(cmd,index-1)));
                             }
                             break;
                    case 'f':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_TRUNC|O_RDWR);
                             if(fd>0){
                                 dup2(fd,2);
                                 exit(recup_redirected(truncSet(cmd,index-1)));
                             }
                             break;
                    case 'g':fd=open(cmd->names[index+1],O_CREAT|O_EXCL|O_APPEND|O_RDWR);
                             if(fd>0){
                                 dup2(fd,2);
                                 exit(recup_redirected(truncSet(cmd,index-1)));
                             }
                             break;
      }
    default: wait(&status); break;
    }
    return status;
}
