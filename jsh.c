#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#define LIMIT_PROMPT 30


char* prompt(int, char**);
int recup_line(char*);
int recupchiffre(char* str);
int recup_redirected(set_word* cmd);
char* chaine(set_word* cmd);
int traitement_cmdInter(char** arg, int nb);
int traitement_cmdExtern(set_word* cmd);
int est_commnde_fg(set_word* cmd);
int isRedirected(set_word* cmd);
int redirect(char redir, set_word* cmd, int index);
int pos_caractere_special(set_word* cmd, int pos);
char redirection_char(set_word* cmd, int pos);


static int stop = 0;
static int vr = 0;
static int signalIgnored[]={SIGINT,SIGTERM,SIGTTIN,SIGQUIT,SIGTTOU,SIGTSTP};


int appliquerActionsurSignaux(struct sigaction *s,int * signal,int size){
	for(size_t i=0;i<size;i++){
		
		int v=sigaction(signal[i], s, NULL);
		if(v<0) return 1;
	}
	return 0;
	
}
enum etat getEtat(int status){
	if(WIFEXITED(status)){
		return DONE;
	}else if(WIFSTOPPED(status)){
		return STOPPED;
	}else if(WIFSIGNALED(status)){
		if(WTERMSIG(status)){
			return  KILLED;
		}
		
		if(WIFSTOPPED(status)){
			return STOPPED;
		}
	}
	return RUNNING;
}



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
	appliquerActionsurSignaux(&sa,signalIgnored,6);
	
	do {

		rl_outstream = stderr;
		//printf("je suis avant recuEtat\n");
		recupEtat();
		//printf("je suis avant afficheJobs\n");
		affiche_Jobs();
		int nbjobs=(globalJobs==NULL)?0:globalJobs->nbJobs;
		char* s = prompt(nbjobs, NULL);
		char* line = readline(s);
		free(s);
		add_history(line);
		if (line != NULL) {
			//printf("je suis apres line \n");
			if (strlen(line) > 0) {
				vr = recup_line(line);
				//printf("retourner du recupline stop %d \n ",stop);
				}
			}
		else {
			//printf("je suis dans le cas ou line est null \n");
			myexit(0, &stop);
			}
		free(line);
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
	//printf("le nbr de cmd %d\n",cmd->nbr);
	if (strcmp(cmd->names[cmd->nbr - 1], "&") == 0) {
		return 1;
		}
	return 0;
	}


// cette focntion sert à récupérer la ligne de commande 
// et de traiter les différente commande
int recup_line(char* line) {
	int v;
	if (strlen(line) == 0) {
		return 0;
		}
	set_word* cmd = cons_index(line);
	v = pos_caractere_special(cmd, 0);
	if (v == (cmd->nbr)) {
		//printf("je suis apres la devant la commande interne\n");
		if (estCommandeInter(cmd->names[0])) {
			v = traitement_cmdInter(cmd->names, cmd->nbr);
			}
		else {
			int bg = 0;
			if ((bg = est_commnde_fg(cmd))) {
				free(cmd->names[cmd->nbr]);
				cmd->names[cmd->nbr - 1] = NULL;
				cmd->nbr--;
				}
			//creer un processus fils si c'est une commande externe 
			int r;
			
			if ((r = fork()) == 0) {
				setpgid(0,0);
				struct sigaction sa;
				memset(&sa, 0, sizeof(struct sigaction));
				sa.sa_handler = SIG_DFL;
				appliquerActionsurSignaux(&sa,signalIgnored,6);
				v = traitement_cmdExtern(cmd);
				free_index(cmd);
				exit(v);
			}
			else { //procesus pere
				int status = 0;
				if (!bg) {
					waitpid(r, &status, 0);
					enum etat etatfils=getEtat(status);
					
					if(!(etatfils==DONE || etatfils==KILLED || etatfils== DETACHED)){
						printf("etat de fils %d\n",etatfils);
						add_Job(cmd,r);
					}
					int fils_vr = WEXITSTATUS(status);
					v = fils_vr;
				}
				else {
					add_Job(cmd, r);
					v = 0;
					}
				}
			}
		}
	else {
		char redir = redirection_char(cmd, v);
		v = redirect(redir, cmd, v);
		}
	free_index(cmd);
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
//sert au traitement des fonction externe
int traitement_cmdExtern(set_word* cmd) {
	execvp(cmd->names[0], cmd->names);
	perror(cmd->names[0]);
	return 1;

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
char* chaine(set_word* cmd) {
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

int pos_caractere_special(set_word* cmd, int pos) {
	for (size_t i = pos;i < (cmd->nbr) - 1;i++) {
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

/*
int isRedirected(set_word* cmd) {
	char redir = '\0';
	int i;
	for (i = 0;i < (cmd->nbr) - 1;++i) {
		if (!strcmp("<", cmd->names[i])) {
			redir = 'a';
			break;
			}
		if (!strcmp(">", cmd->names[i])) {
			redir = 'b';
			break;
			}
		if (!strcmp(">|", cmd->names[i])) {
			redir = 'c';
			break;
			}
		if (!strcmp(">>", cmd->names[i])) {
			redir = 'd';
			break;
			}
		if (!strcmp("2>", cmd->names[i])) {
			redir = 'e';
			break;
			}
		if (!strcmp("2>|", cmd->names[i])) {
			redir = 'f';
			break;
			}
		if (!strcmp("2>>", cmd->names[i])) {
			redir = 'g';
			break;
			}

		}
	if (redir != '\0') {
		return redirect(redir,cmd,i);
	}
	return 1;
}
*/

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
			//printf("je suis la numero de fd %d\n",fd);
			if (fd > 0) {
				dup2(fd, 1);
				//printf("je suis la 379\n");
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
			//printf("je suis >>\n");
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

void deredirection(char redir,int fdint,int fdout,int fderr){
	switch (redir) {
			case 'a': dup2(fdint, 0);break;
			case 'b': dup2(fdout, 1);break;
			case 'c': dup2(fdout, 1);break;
			case  'd':dup2(fdout, 1);break;
			case 'e': dup2(fderr, 2);break;
			case 'f':dup2(fderr, 2);break;
			case 'g':dup2(fderr, 2);break;
			default: break;
	}

}

int redirect(char redir, set_word* cmd, int index) {
	int fdint = dup(STDIN_FILENO);
	int fdout = dup(STDOUT_FILENO);
	int fderr = dup(STDERR_FILENO);
	int pos = index;
	int v = 0;

	char redirectab[20];
	memset(redirectab,0,20);
	int postab=0;
	redirectab[0]=redir;
	while (index != (cmd->nbr - 1)) {
		//printf("index %d \n", index);
		v = redirectSortieEntree(redir, cmd, index);
		if (v != 0) {
			break;
		}
		index++;
		//printf("index %d \n", index);
        
		if (index < (cmd->nbr - 1)) {
			index = pos_caractere_special(cmd, index);
			redir = redirection_char(cmd, index);
			if(redir!='0'){
				postab++;
				redirectab[postab]=redir;
			}
		}

	}
	if (v == 0) { // la redirection est reussi
		set_word* trunc = truncSet(cmd, pos);
		char* s = toString(trunc);

		v = recup_line(s);
		
		free_index(trunc);
		free(s);

	}
	for(size_t i=0;redirectab[i]!=0;i++){
		deredirection(redirectab[i],fdint,fdout,fderr);
	}

	return v;
}
