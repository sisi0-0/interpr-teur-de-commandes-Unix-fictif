#include "necessaryBib.h"
#include "cmdInter.h"


#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(char *);

int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd);
void un_tour_au_jobtab();	
int myexit(int r);

int stop = 0;
int vr = 0;
//int fils=0;
pid_t jobtab[200];
char cmdtab[200][PATH_MAX];
int sizetab=0;

enum Etat{
	Running,Stopped,Done
};typedef enum Etat Etat;

int myexit(int r){
	un_tour_au_jobtab();
	if(sizetab==0){
		stop=1;
		return r;
	}else{
		stop=0;
		printf("des jobs en cours d'exécution\n");
		return 1;
	}
}



int main(void) {
	repCourant = construirePath();
	memset(jobtab,0,sizeof(jobtab));
	
	//rl_outstream = stderr;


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
		char* s = prompt(0, NULL);
		char tmp[PATH_MAX];
		sprintf(tmp,"%s",s);
		free(s);
		char* line = readline(tmp);
		add_history(line);
		if (line != NULL) {
			if (strlen(line) > 0) {
				vr=recup_line(line);
				if(vr!=0){
					rl_outstream = stderr;
				}
				free(line);
			}else{
				printf("\n");
			}

		}
		else {
			myexit(0);
		}
		un_tour_au_jobtab();
		
		} while (!stop);

		free(repCourant);
		free(precRepTravail);

		return vr;

	}

// l'affichage des lignes de commande et de leur execution

char* prompt(int jobs, char** cmd) {
	char* res = malloc(sizeof(char) * PATH_MAX);
	sprintf(res, "\001");
	char couleur[20];

	sprintf(couleur, "\033[33m[%d]", jobs);
	strcat(res, couleur);
	//printf("test1:%s?\n",res);
	char prompt[LIMIT_PROMPT];
	prompt[0] = '\0';

	if (strlen(repCourant) >= LIMIT_PROMPT) {
		sprintf(prompt, "%s", "...");
		strcat(prompt, repCourant + (strlen(repCourant) - 20));
		}
	else strcat(prompt, repCourant);
	//printf("promp val :%s\n",prompt);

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

void affiche_job(int job,int etat,char *cmd){
     /*[nomero job] pid etat nomdelacommande*/
	 char *etatname=get_Enum_name(etat);
	printf("[%d] %d %s %s\n",job+1,jobtab[job],etatname,cmd);
	free(etatname);

}

int est_commnde_fg(set_word *cmd){
	if(strcmp(cmd->names[cmd->nbr-2],"&")==0){
		return 1;
	}
	return 0;
}
void create_job(pid_t id,char * cmd){
	jobtab[sizetab]=id;
	sprintf(cmdtab[sizetab],"%s",cmd);
	sizetab++;

}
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

// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
int recup_line(char * line) {
	int v;
	set_word * cmd=cons_index(line);
	if (estCommandeInter(cmd->names[0])) {
		vr = traitement_cmdInter(cmd->names, cmd->nbr);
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
				create_job(r,line);
				affiche_job(sizetab-1,Running,line);
				v=0;
			}
		}
	}
	free_index(cmd);
	return vr;
}


// permet d'appeler les commandes internes

int traitement_cmdInter(char** arg, int nb) {

	if (strcmp(arg[0], "cd") == 0) {
		//soucis dans la commande cd
		// change le repCourant mais pas correctement
		return cd(arg[1]);

	}
	else if (strcmp(arg[0], "pwd") == 0) {
		return pwd();
		}
	else if (strcmp(arg[0], "?") == 0) {
		printf("%d\n", vr);
		return 0;
		}
	else if (strcmp(arg[0], "exit") == 0) {
		stop = 1;
		int v=(arg[1]==NULL)?0:atoi(arg[1]);
		return myexit(v);
	}else {
		return 1;
	}

}
//sert au traitement des fonction externe
int traitement_cmdExtern(set_word* cmd) {

	execvp(cmd->names[0], cmd->names);
	perror(cmd->names[0]);
	return 1;

}
int pos_caractère_special(set_word* cmd) {
	for (size_t i = 0;i < cmd->nbr;i++) {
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

