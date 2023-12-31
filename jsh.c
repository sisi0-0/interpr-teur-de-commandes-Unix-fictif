#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#include <signal.h>
#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(char*);
int recupchiffre(char* str);
int recup_redirected(set_word* cmd);
int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd, int bg);
int est_commnde_fg(set_word* cmd);
int isRedirected(set_word* cmd);
int redirect(char* redir, int* pos, set_word* cmd, int index);
int pos_caractere_special(set_word* cmd, int pos);
char redirection_char(set_word* cmd, int pos);
int countPipe(set_word* cmd);
int traitement_commande(set_word* cmd,int bg);



static int stop = 0;
static int vr = 0;
static int signalIgnored[] = { SIGINT,SIGTERM,SIGTTIN,SIGQUIT,SIGTTOU,SIGTSTP };


int appliquerActionsurSignaux(struct sigaction* s, int* signal, int size) {
	for (size_t i = 0;i < size;i++) {
		int v = sigaction(signal[i], s, NULL);
		if (v < 0) return 1;
		}
	return 0;

	}





int main(void) {
	//initialiser le repertoire du travail
	repCourant = construirePath();
	struct sigaction sa;
	memset(&sa, 0, sizeof(struct sigaction));
	sa.sa_handler = SIG_IGN;
	appliquerActionsurSignaux(&sa, signalIgnored, 6);

	do {

		rl_outstream = stderr;
		//printf("je suis avant recuEtat\n");
		recupEtat();
		//printf("je suis avant afficheJobs\n");
		affiche_Jobs();
		int nbjobs = (globalJobs == NULL) ? 0 : globalJobs->nbJobs;
		char* s = prompt(nbjobs, NULL);
		char* line = readline(s);
		free(s);
		add_history(line);
		if (line != NULL) {
			if (strlen(line) > 0) {
				vr = recup_line(line);
				//printf("retourner du recupline\n");
				}
			}
		else {
			myexit(0, &stop);
		}
		free(line);
		} while (!stop);

		free(repCourant);
		free(precRepTravail);
		if (globalJobs != NULL) {
			freeGlobaljobs();
		}

		return vr;

	}

// l'affichage des lignes de commande et de leur execution

char* prompt(int jobs, char** cmd) {
	char* res = malloc(sizeof(char) * PATH_MAX);
	sprintf(res, "\001");
	char couleur[20];

	sprintf(couleur, "\033[33m[%d]", jobs);
	strcat(res, couleur);
	char prompt[LIMIT_PROMPT];
	prompt[0] = '\0';

	if (strlen(repCourant) >= LIMIT_PROMPT) {
		sprintf(prompt, "%s", "...");
		strcat(prompt, repCourant + (strlen(repCourant) - 22));
		}
	else strcat(prompt, repCourant);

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



int est_commnde_fg(set_word* cmd) {
	if (cmd->nbr>=2 && strcmp(cmd->names[cmd->nbr - 1], "&") == 0) {
		return 1;
	}
	return 0;
}



// fonction traite une commande y compris les redirections
// return 0 si reussi
//  0 sinon
int traitement_commande(set_word* cmd,int bg) {
	int v=0;
	

	// on construit un taleau de carctere de redirection
	// et un tableau de positions des caractère de redirection
	char redirtab[20];
	int pos_caractere[20];
	memset(redirtab, '\0', 20);
	int fdin=dup(STDIN_FILENO);
	int fdout=dup(STDOUT_FILENO);
	int fdeer=dup(STDERR_FILENO);
	
	//printf("apres initialisation\n");
	
	int i = 0;
	int tmp = pos_caractere_special(cmd,0);
	//printf("tmp : %d et le nombre cmd->nbr %d \n",tmp,cmd->nbr);

	while (tmp < cmd->nbr) {
		redirtab[i]=redirection_char(cmd,tmp);
		pos_caractere[i] = tmp;
		i++;
		//printf("je suis la\n");
		tmp = pos_caractere_special(cmd, tmp+1);
		//printf("%d \n",tmp);
	}

	// on effectue les redirections (autres que | et <())
	//si il existe
	//printf("je suis avant i-1\n");
	if(i>0){
		//printf("je suis avant redir\n")
		v = redirect(redirtab, pos_caractere, cmd, i);
		//printf("je suis apre redir\n");
		
	}
	

	// on lance la commande
	//print_index(cmd);
	if(!v){
			if (estCommandeInter(cmd->names[0])) {
			
			v = traitement_cmdInter(cmd->names, cmd->nbr);
			
		}
		else {
			//printf("je suis dans traitement externe\n");
			int fils;
			int pos=pos_caractere_special(cmd,0);
			//printf("pos :%d\n",pos);
			set_word *cmdprincipale=truncSet(cmd,pos);

			v=traitement_cmdExtern(cmdprincipale,bg);
			free_index(cmdprincipale);
			
			
		}

	}
	
	dup2(fdin,STDIN_FILENO);
	dup2(fdout,STDOUT_FILENO);
	dup2(fdeer,STDERR_FILENO);
	close(fdeer);
	close(fdout);
	close(fdin);

	return v;

}

// permet d'appeler les commandes internes



int traitement_cmdInter(char** arg, int nb) {

	if (strcmp(arg[0], "cd") == 0) {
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
		int v = (arg[1] == NULL) ? vr : atoi(arg[1]);
		//printf("valeur v %d\n",v);
		return myexit(v, &stop);

		}
	else if (strcmp(arg[0], "jobs") == 0) {
		recupEtat();
		if (nb == 2) {
			return myjobs(*arg[1] + 1, NULL);
			}
		return myjobs(0, NULL);
		}
	else if (strcmp(arg[0], "kill") == 0) {
		switch (nb) {
			case 2:
				if (*arg[1] == '%') {
					int num = recupchiffre(arg[1]);
					return mykill(num, SIGTERM);
					}
				else return mykill(atoi(arg[1]), SIGTERM);
			case 3:
				if (*arg[2] == '%') {
					int num = recupchiffre(arg[2]);
					return mykill(num, atoi(arg[1]) * -1);
					}
				else {
					return mykill(atoi(arg[2]), atoi(arg[1]) * -1);
					}
			}
		}
	else return 1;

	return 0;
	}

int code_fils(set_word *cmd,int bg,int pgid) {
	int v = 0;
	setpgid(0, pgid);

	if (isatty(STDIN_FILENO) && !bg) {
		if ((tcsetpgrp(STDIN_FILENO, getpid())) < 0) {
			perror("tcsetpgrp in ");
		}
	}
	//remet à action default pour les signaux ignoré sauf SIGTTOU
	struct sigaction sa;
	memset(&sa, 0, sizeof(struct sigaction));
	sa.sa_handler = SIG_DFL;
	appliquerActionsurSignaux(&sa, signalIgnored, 6);
	sa.sa_handler = SIG_IGN;
	sigaction(SIGTTOU, &sa, NULL);

	// lancer la commande
	execvp(cmd->names[0], cmd->names);
	perror(cmd->names[0]);
	free_index(cmd);
	v = 1;
	return v;
}
int code_parent(int fpid,int pgid,int cmd,int bg){
	int status = 0;
	int v=0;
		if (!bg) {
			if (waitpid(fpid, &status, WUNTRACED) < 0) {
				perror("wait");
			}

				int etat = getEtat(status);
			if (etat == STOPPED) {
				add_Job(cmd, fpid);
				globalJobs->premier->etat = etat;
				globalJobs->premier->etatchange = 1;
				dprintf(STDERR_FILENO, "\n");
			}else {
				v = WEXITSTATUS(status);
			}
		}else {
			add_Job(cmd, pgid);
			v = 0;
		}
		tcsetpgrp(STDIN_FILENO, getpid());
		return v;
}
//sert au traitement des commande externe simple
int traitement_cmdExtern(set_word* cmd, int bg) {
	int v = 0;

	//creer un processus fils si c'est une commande externe
	int r;
	if ((r = fork()) == 0) {
		v = code_fils(cmd,bg,0);
		exit(v);

	}else{
		v=code_parent(r,r,cmd,bg);
	}
	
	return v;
}



int recupchiffre(char* str) {
	char digits[strlen(str)];
	int j = 0, i = 0;
	for (; i < strlen(str); i++) {
		if (isdigit(str[i])) {
			digits[j] = str[i];
			j++;
			}
		}
	digits[j] = '\0';

	return atoi(digits);

	}



char redirection_char(set_word* cmd, int pos) {
	if (pos < (cmd->nbr - 1)) {
		if (!strcmp("<", cmd->names[pos])) {
			return  'a';
			}
		if (!strcmp(">", cmd->names[pos])) {
			return  'b';
			}
		if (!strcmp(">|", cmd->names[pos])) {
			return  'c';
			}
		if (!strcmp(">>", cmd->names[pos])) {
			return  'd';

			}
		if (!strcmp("2>", cmd->names[pos])) {
			return  'e';
			}
		if (!strcmp("2>|", cmd->names[pos])) {
			return 'f';
			}
		if (!strcmp("2>>", cmd->names[pos])) {
			return 'g';
			}



		}
	return '0';

	}


int redirectSortieEntree(char redir, set_word* cmd, int index) {
	int fd;
	switch (redir) {
		case 'a':fd = open(cmd->names[index + 1], O_RDONLY);
			if (fd > 0) {
				dup2(fd, 0);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}

			break;
		case 'b':fd = open(cmd->names[index + 1], O_CREAT | O_EXCL | O_RDWR, 0666);
			if (fd > 0) {
				dup2(fd, 1);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		case 'c':fd = open(cmd->names[index + 1], O_CREAT | O_TRUNC | O_WRONLY, 0666);
			if (fd > 0) {
				dup2(fd, 1);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		case 'd':
			fd = open(cmd->names[index + 1], O_CREAT | O_APPEND | O_WRONLY, 0666);
			if (fd > 0) {
				dup2(fd, 1);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		case 'e':fd = open(cmd->names[index + 1], O_CREAT | O_EXCL | O_RDWR, 0666);
			if (fd > 0) {
				dup2(fd, 2);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		case 'f':fd = open(cmd->names[index + 1], O_CREAT | O_TRUNC | O_WRONLY, 0666);
			if (fd > 0) {
				dup2(fd, 2);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		case 'g':fd = open(cmd->names[index + 1], O_CREAT | O_APPEND | O_WRONLY, 0666);
			if (fd > 0) {
				dup2(fd, 2);
				}
			else {
				perror(cmd->names[index + 1]);
				return 1;
				}
			break;
		default: break;
		}
	return 0;

	}



int redirect(char* redir, int* pos, set_word* cmd, int length) {
	/*int fdint = dup(STDIN_FILENO);
	int fdout = dup(STDOUT_FILENO);
	int fderr = dup(STDERR_FILENO); */


	/*char redirectab[20];
	memset(redirectab, 0, 20);
	int postab = 0;
	redirectab[0] = redir;

	/*while (index != (cmd->nbr - 1)) {
		v = redirectSortieEntree(redir, cmd, index);
		if (v != 0) {
			break;
			}
		index++;
		//printf("index %d \n", index);

		if (index < (cmd->nbr - 1)) {
			index = pos_caractere_special(cmd, index);
			redir = redirection_char(cmd, index);
			if (redir != '0') {
				postab++;
				redirectab[postab] = redir;
			}
		}

	}

	/*if (v == 0) { // la redirection est reussi
		set_word* trunc = truncSet(cmd, pos);
		v = traitement_commande(cmd);
		free_index(trunc);

	}
	/*for (size_t i = 0;redirectab[i] != 0;i++) {
		deredirection(redirectab[i], fdint, fdout, fderr);
	}
*/
	int v = 0;
	for (size_t i = 0;i < length;i++) {
		v = redirectSortieEntree(redir[i], cmd, pos[i]);
		}
	return v;
	}




int countPipe(set_word* cmd) {
	int n = 0;
	for (int i = 0;i < cmd->nbr;i++) {
		if (strcmp(cmd->names[i], "|") == 0) {
			n++;
			}
		}
	return n;
	}


/*
int fonction(){
		int nbrpipe=0;
		for(size_t i=0;i<nbrpipe+1;i++){
			// on ferme les pipe intiles

			for(size_t j=0;j<nbrpipe;j++){
				if(i==0){
					if(j!=i){
						closepipe(fds[j]);
					}
				}else if (i==nbrpipe)
				{
					if(j!=(i-1)){
						closepipe(fds[j]);
					}

				}else{
					if(j!=i && j!=(i-1)){
						closepipe(fds[j]);
					}

				}
				
			}
			if(i==0){
				// si c'est la premiere commande
				// pas besoin lecteur
				close(fds[i][0]);
				v=traitement_commande(cmds[i],fds[i][1],STDIN_FILENO,pgrd);
			}
		}
}
*/

int recup_line(char* line) {
	int v;
	int tmp;
	if (strlen(line) == 0) {
		return 0;
		}
	//le commande est devenu un ensemble de mot 
	//enregistré dans la structure set_word
	//printf("avant nbrPIpe\n");
	set_word* cmd = cons_index(line);
	// pos_caractère_special envoie l'indice du caractère si on le trouve
	//sinon le nombre de mot : cmd->nbr
	//tmp = pos_caractere_special(cmd, 0);
	//printf("avant nbrPIpe\n");

	// test si c'est une commande en arriere-plan
	int bg = 0;
	
	if ((bg = est_commnde_fg(cmd))) {
	
		//printf("je suis là\n");
		free(cmd->names[cmd->nbr - 1]);
		cmd->names[cmd->nbr - 1] = NULL;
		cmd->nbr--;
	}

	int nbrpipe = countPipe(cmd);
	if (nbrpipe <= 0) {
		//printf("apres\n");
		//printf("traitemen commande\n");
		v = traitement_commande(cmd,bg);
		//printf("traitemen commande\n");

	}
	else {
		int pgrd = 0;

		// on prepare les pipes utilisée
		int fds[nbrpipe][2];
		for (size_t i = 0;i < nbrpipe;i++) {
			if (pipe(fds[i]) == -1) {
				perror(line);
				}
			}

		//faire un tableau de sous cmds
		set_word* cmds[nbrpipe + 1];
		int j = 0;
		char tmp[strlen(line) + 1];
		sprintf(tmp, "%s", line);
		char* strToken = strtok(tmp, "|");
		while (strToken != NULL) {
			char cmd[100];
			sprintf(cmd, "%s", strToken);
			cmds[j] = cons_index(cmd);
			j++;
			strToken = strtok(NULL, "|");
		}
		/*for(int i=0;i<nbrpipe+1;i++){
			print_index(cmds[i]);
		}*/
		// on traitement les commandes 
		int nbrcommande=nbrpipe+1;
		int pid;
		int pgid=0;
		for(size_t i=0;i<nbrcommande;i++){
			
			if((pid=fork())==0){
				//code de redirection 
				

				//code de fils
				code_fils(cmds,bg,pgid);
				
				exit(1);
			}
			if(i==0){
				pgid=pid;
			} 
			//creer un job 
			// puis ajouter les processus une par une dans le job 

			//puis l'ajouter a la globalJObs
			
		}
		// si la commande est terminer 



	}

	free_index(cmd);
	return v;

}

int pos_caractere_special(set_word* cmd, int pos) {
	for (size_t i = pos;i < cmd->nbr;i++) {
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





