#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(char *);

int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd);
void un_tour_au_jobtab();	


pid_t jobtab[200];
char cmdtab[200][PATH_MAX];
int sizetab=0;



static int stop=1;
static int vr=0;




int main(void) {
	//initialiser le repertoire du travail 
	repCourant = construirePath();
	// initialiser la liste de job 
	initGlobalJob(); 
    // ajout job test
	printf("debut\n");
	set_word *test = cons_index("test1");
    pid_t pid = 123;
    add_Job(test, pid);
	printf("pointeur de globalJObs Courant %p , pointeur de denier bloc %p \n",)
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

	rl_outstream = stderr;
	do {
		char* s = prompt(0, NULL);
		char tmp[PATH_MAX];
		sprintf(tmp,"%s",s);
		free(s);

		 // ajout job test
    /*set_word *test = cons_index("test1");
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
	*/
		char* line = readline(tmp);
		add_history(line);
		if (line != NULL) {
			if (strlen(line) > 0) {
				vr=recup_line(line);
				free(line);
			}
		}
		else {
			break;
			myexit(0,&stop);
		}
		/*un_tour_au_jobtab();*/
		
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
/*
char * get_Enum_name(Etat e){
	char *s=malloc(10);
	s[0]='\0';
	switch (e)
	{
	case 0 : 
		strcat(s,"Running");
		break;
	case 1:
		strcat(s,"Stopped");
		break;
	
	default:
		strcat(s,"Done");
		break;
	}
	return s;
}
*/

/*void affiche_job(int job,int etat,char *cmd){
     /*[nomero job] pid etat nomdelacommande
	char *etatname=get_Enum_name(etat);
	printf("[%d] %d %s %s\n",job+1,jobtab[job],etatname,cmd);
	free(etatname);

}*/

int est_commnde_fg(set_word *cmd){
	if(strcmp(cmd->names[cmd->nbr-2],"&")==0){
		return 1;
	}
	return 0;
}
/*
void create_job(pid_t id,char * cmd){
	jobtab[sizetab]=id;
	sprintf(cmdtab[sizetab],"%s",cmd);
	sizetab++;

}
*/
/*
void un_tour_au_jobtab(){
	int changementtab=0;
	if(sizetab>0){
		int status=0;
		for(size_t i=0;i<sizetab;i++){
			if(waitpid(jobtab[i],&status,WNOHANG)!=0){
				if(WIFEXITED(status)){
				changementtab=1;
				affiche_job(i,Done,cmdtab[i]);
				sizetab--;
				}
			}
			
		}

	}
	//si il y a un changement il faut réorganiser la table.
	
}
*/

// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
int recup_line(char * line) {
	int v;
	set_word * cmd=cons_index(line);
	if (estCommandeInter(cmd->names[0])) {
		v= traitement_cmdInter(cmd->names, cmd->nbr);
	}
	else {
		int bg=0;
		if((bg=est_commnde_fg(cmd))){
			free(cmd->names[cmd->nbr-1]);
			cmd->names[cmd->nbr-2]=NULL;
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
				/*
				create_job(r,line);
				affiche_job(sizetab-1,Running,line);
				v=0;
				*/
				add_Job(cmd,r);
				affiche(globalJobs->dernier);
				v=0;
			}
		}
	}
	free_index(cmd);
	return v;

}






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
        stop = 1;
		int v=(arg[1]==NULL)?vr:atoi(arg[1]);
		return myexit(v,&stop);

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