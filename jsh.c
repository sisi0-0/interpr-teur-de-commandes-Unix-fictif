#include "necessaryBib.h"
#include "cmdInter.h"
#include "job.h"
#include <ctype.h>
#include <signal.h>
#define LIMIT_PROMPT 30

char *prompt(int, char **);
int recup_line(char *);
int recupchiffre(char *str);
int recup_redirected(set_word *cmd);
int traitement_cmdInter(char **arg, int nb);
int traitement_cmdExtern(set_word *cmd, int bg);
int est_commnde_fg(set_word *cmd);
int isRedirected(set_word *cmd);
int redirect(char *redir, int *pos, set_word *cmd, int index);
int pos_caractere_special(set_word *cmd, int pos);
char redirection_char(set_word *cmd, int pos);
int countPipe(set_word *cmd);
int traitement_commande(set_word *cmd, int bg);
char * traitement_cmdsSub(set_word *cmd,char *line,int bg);
int countSub(set_word *cmd);

// boolean pour la boucle d'invitation de commande .
static int stop = 0;
//valeur de retour de la derniere commande 
static int vr = 0;

// tableau de signal ignorée par jsh
static int signalIgnored[] = {SIGINT, SIGTERM, SIGTTIN, SIGQUIT, SIGTTOU, SIGTSTP};

// tableau fd pipe ouvert pour les commandes substutions 
static int tabfdopen[30];
static int nbrfdopen=0;

// tableau fd  ouvert pour les commandes  dans <( )
static int nbrcmdSub=0;

int appliquerActionsurSignaux(struct sigaction *s, int *signal, int size)
{
	for (size_t i = 0; i < size; i++)
	{
		int v = sigaction(signal[i], s, NULL);
		if (v < 0)
			return 1;
	}
	return 0;
}

int main(void)
{
	// initialiser le repertoire du travail
	repCourant = construirePath();
	struct sigaction sa;
	memset(&sa, 0, sizeof(struct sigaction));
	sa.sa_handler = SIG_IGN;
	appliquerActionsurSignaux(&sa, signalIgnored, 6);

	do
	{

		rl_outstream = stderr;
		// printf("je suis avant recuEtat\n");
		recupEtat();
		//printf("je suis avant afficheJobs\n");
		affiche_Jobs();
		int nbjobs = (globalJobs == NULL) ? 0 : globalJobs->nbJobs;
		char *s = prompt(nbjobs, NULL);
		char *line = readline(s);
		free(s);
		add_history(line);
		if (line != NULL)
		{
			if (strlen(line) > 0)
			{
				vr = recup_line(line);
				// printf("retourner du recupline\n");
			}
		}
		else
		{
			myexit(0, &stop);
		}
		free(line);
	} while (!stop);

	free(repCourant);
	free(precRepTravail);
	if (globalJobs != NULL)
	{
		freeGlobaljobs();
	}

	return vr;
}

// l'affichage des lignes de commande et de leur execution

char *prompt(int jobs, char **cmd)
{
	char *res = malloc(sizeof(char) * PATH_MAX);
	sprintf(res, "\001");
	char couleur[20];

	sprintf(couleur, "\033[33m[%d]", jobs);
	strcat(res, couleur);
	char prompt[LIMIT_PROMPT];
	prompt[0] = '\0';

	if (strlen(repCourant) >= LIMIT_PROMPT)
	{
		sprintf(prompt, "%s", "...");
		strcat(prompt, repCourant + (strlen(repCourant) - 22));
	}
	else
		strcat(prompt, repCourant);

	char *tmp = malloc(sizeof(char) * PATH_MAX);
	sprintf(tmp, "\033[36m%s\033[00m", prompt);
	strcat(res, tmp);
	if (cmd != NULL)
	{
		char const *c = (cmd[2] == NULL) ? "" : cmd[2];
		sprintf(tmp, "\033[00m$ %s %s", cmd[1], c);
	}
	else
	{
		sprintf(tmp, "$ ");
	}
	strcat(res, tmp);
	free(tmp);

	strcat(res, "\002");
	return res;
}

int est_commnde_fg(set_word *cmd)
{
	if (cmd->nbr >= 2 && strcmp(cmd->names[cmd->nbr - 1], "&") == 0)
	{
		return 1;
	}
	return 0;
}

// fonction traite une commande y compris les redirections
// return 0 si reussi
//  0 sinon
int traitement_commande(set_word *cmd, int bg)
{
	int v = 0;

	// on construit un taleau de carctere de redirection
	// et un tableau de positions des caractère de redirection
	char redirtab[20];
	int pos_caractere[20];
	memset(redirtab, '\0', 20);
	int fdin = dup(STDIN_FILENO);
	int fdout = dup(STDOUT_FILENO);
	int fdeer = dup(STDERR_FILENO);

	// printf("apres initialisation\n");

	int i = 0;
	int tmp = pos_caractere_special(cmd, 0);
	// printf("tmp : %d et le nombre cmd->nbr %d \n",tmp,cmd->nbr);

	while (tmp < cmd->nbr)
	{
		redirtab[i] = redirection_char(cmd, tmp);
		pos_caractere[i] = tmp;
		i++;
		// printf("je suis la\n");
		tmp = pos_caractere_special(cmd, tmp + 1);
		// printf("%d \n",tmp);
	}

	// on effectue les redirections (autres que | et <() et |)
	// si il existe
	set_word *cmdtrunc;
	int pos = cmd->nbr;
	if (i > 0)
	{
		// printf("je suis avant redir\n")
		v = redirect(redirtab, pos_caractere, cmd, i);
		// printf("je suis apre redir\n");
		pos = pos_caractere[0];
	}
	cmdtrunc = truncSet(cmd, pos);

	if (!v)
	{
		if (estCommandeInter(cmd->names[0]))
		{
			//printf("commande interne\n");
			v = traitement_cmdInter(cmdtrunc->names, cmdtrunc->nbr);
		}
		else
		{
			//printf("commande externer\n");
			v = traitement_cmdExtern(cmdtrunc, bg);
		}
	}
	free_index(cmdtrunc);
	dup2(fdin, STDIN_FILENO);
	dup2(fdout, STDOUT_FILENO);
	dup2(fdeer, STDERR_FILENO);
	close(fdeer);
	close(fdout);
	close(fdin);

	return v;
}

int redirect_cmdPipe(set_word *cmd, int indexcmd, int indexfin)
{
	int v = 0;
	char redirtab[20];
	int pos_caractere[20];
	memset(redirtab, '\0', 20);

	// printf("apres initialisation\n");

	int i = 0;
	int tmp = pos_caractere_special(cmd, 0);
	// printf("tmp : %d et le nombre cmd->nbr %d \n",tmp,cmd->nbr);
	// printf("indexcmd %d et indexfin %d \n",indexcmd,indexfin);
	while (tmp < cmd->nbr)
	{
		redirtab[i] = redirection_char(cmd, tmp);
		pos_caractere[i] = tmp;
		// printf("%c\n",redirtab[i]);
		if (indexcmd == 0)
		{
			if (redirtab[i] > 'a' && redirtab[i] < 'e')
			{
				v = 1;
				break;
			}
		}
		else if (indexcmd == (indexfin - 1))
		{
			if (redirtab[i] < 'b')
			{
				v = 1;
				break;
			}
		}
		else
		{
			if (redirtab[i] < 'e')
			{
				v = 1;
				break;
			}
		}

		i++;
		tmp = pos_caractere_special(cmd, tmp + 1);
	}

	if (!v)
	{
		
		if (i > 0)
		{
			//printf("redirection \n");
			v = redirect(redirtab, pos_caractere, cmd, i);
		}
	}
	//printf("je suis dans redirect cmppiepe\n");

	return v;
}

// permet d'appeler les commandes internes

int traitement_cmdInter(char **arg, int nb)
{

	if (strcmp(arg[0], "cd") == 0)
	{
		return cd(arg[1]);
	}
	else if (strcmp(arg[0], "pwd") == 0)
	{
		return pwd();
	}
	else if (strcmp(arg[0], "?") == 0)
	{
		printf("%d\n", vr);
		return 0;
	}
	else if (strcmp(arg[0], "exit") == 0)
	{
		int v = (arg[1] == NULL) ? vr : atoi(arg[1]);
		// printf("valeur v %d\n",v);
		return myexit(v, &stop);
	}
	else if (strcmp(arg[0], "jobs") == 0)
	{
		recupEtat();
		if (nb == 2)
		{
			return myjobs(*arg[1] + 1, NULL);
		}
		return myjobs(0, NULL);
	}
	else if (strcmp(arg[0], "kill") == 0)
	{
		switch (nb)
		{
		case 2:
			if (*arg[1] == '%')
			{
				int num = recupchiffre(arg[1]);
				return mykill(num, SIGTERM);
			}
			else
				return mykill(atoi(arg[1]), SIGTERM);
		case 3:
			if (*arg[2] == '%')
			{
				int num = recupchiffre(arg[2]);
				return mykill(num, atoi(arg[1]) * -1);
			}
			else
			{
				return mykill(atoi(arg[2]), atoi(arg[1]) * -1);
			}
		}
	}else if (strcmp(arg[0], "bg")==0 || strcmp(arg[0], "fg")==0){
		if(nb!=2){
			return 1;
		}else{
			int jn=recupchiffre(arg[1]);
			if(strcmp(arg[0], "bg")==0){
				return bg(jn);
			}else{
				return fg(jn);
			}
		}

	}else return 1;

	return 0;
}

int code_fils(set_word *cmd, int bg, int pgid)
{

	setpgid(0, pgid);

	if (isatty(STDIN_FILENO) && !bg)
	{
		if ((tcsetpgrp(STDIN_FILENO, getpid())) < 0)
		{
			perror("tcsetpgrp in ");
		}
	}
	// remet à action default pour les signaux ignoré sauf SIGTTOU
	struct sigaction sa;
	memset(&sa, 0, sizeof(struct sigaction));
	sa.sa_handler = SIG_DFL;
	appliquerActionsurSignaux(&sa, signalIgnored, 6);
	if (!bg)
	{
		sa.sa_handler = SIG_IGN;
		sigaction(SIGTTOU, &sa, NULL);
	}

	// lancer la commande
	if (estCommandeInter(cmd->names[0]))
	{
		return traitement_cmdInter(cmd->names, cmd->nbr);
	}
	else
	{
		execvp(cmd->names[0], cmd->names);
		perror(cmd->names[0]);
	}

	return 1;
}
int code_parent(int pid, int pgid, set_word *cmd, int bg, int cmdindex, set_word *maincmd)
{
	int v = 0;
	int status = 0;
	if (!bg)
	{
		if (waitpid(pid, &status, WUNTRACED) < 0)
		{
			perror("wait");
		}

		int etat = getEtat(status);
		if (etat == STOPPED)
		{
			if (cmdindex == 0)
			{
				add_Job(maincmd, cmd, pgid);
				globalJobs->premier->etat = etat;
				globalJobs->premier->etatchange = 1;
				dprintf(STDERR_FILENO, "\n");
			}
			else
			{
				add_process(globalJobs->premier, pid, cmd);
			}
		}
		else
		{
			v = WEXITSTATUS(status);
			//printf("je suis dans traitemen extern \n");
			if(nbrcmdSub>0){
				freeJobs(globalJobs->premier->nb);
				nbrcmdSub=0;
			}
		
		}
	}
	else
	{
		if (cmdindex == 0 && nbrcmdSub==0)
		{
			add_Job(maincmd, cmd, pgid);
			v = 0;
			//printf("dans codeparent cmd cmd\n");

		}
		else
		{
			add_process(globalJobs->premier, pid, cmd);
		}
	}


	return v;
}
// sert au traitement des commande externe simple
int traitement_cmdExtern(set_word *cmd, int bg)
{
	int v = 0;

	// creer un processus fils si c'est une commande externe
	int r;
	if ((r = fork()) == 0)
	{
		v = code_fils(cmd, bg, r);

		free_index(cmd);
		exit(1);
	}
	else
	{ 
		v = code_parent(r, r, cmd, bg, 0, cmd);
	}
	if (!bg)
	{
		tcsetpgrp(STDIN_FILENO, getpid());
	}

	return v;
}

int recupchiffre(char *str)
{
	char digits[strlen(str)];
	int j = 0, i = 0;
	for (; i < strlen(str); i++)
	{
		if (isdigit(str[i]))
		{
			digits[j] = str[i];
			j++;
		}
	}
	digits[j] = '\0';

	return atoi(digits);
}

char redirection_char(set_word *cmd, int pos)
{
	if (pos < (cmd->nbr - 1))
	{
		if (!strcmp("<", cmd->names[pos]))
		{
			return 'a';
		}
		if (!strcmp(">", cmd->names[pos]))
		{
			return 'b';
		}
		if (!strcmp(">|", cmd->names[pos]))
		{
			return 'c';
		}
		if (!strcmp(">>", cmd->names[pos]))
		{
			return 'd';
		}
		if (!strcmp("2>", cmd->names[pos]))
		{
			return 'e';
		}
		if (!strcmp("2>|", cmd->names[pos]))
		{
			return 'f';
		}
		if (!strcmp("2>>", cmd->names[pos]))
		{
			return 'g';
		}
		if(!strcmp("<(",cmd->names[pos])){
			return 'h';
		}
	}
	return '0';
}

int redirectSortieEntree(char redir, set_word *cmd, int index)
{
	int fd;
	//print_index(cmd);
	//printf("cmd->nbr %d \n",cmd->nbr);
	if(cmd->nbr-1 == index){
		return 2;
	}
	switch (redir)
	{
	case 'a':
		fd = open(cmd->names[index + 1], O_RDONLY);
		if (fd > 0)
		{
			dup2(fd, 0);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}

		break;
	case 'b':
		fd = open(cmd->names[index + 1], O_CREAT | O_EXCL | O_RDWR, 0666);
		if (fd > 0)
		{
			dup2(fd, 1);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	case 'c':
		fd = open(cmd->names[index + 1], O_CREAT | O_TRUNC | O_WRONLY, 0666);
		if (fd > 0)
		{
			dup2(fd, 1);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	case 'd':
		fd = open(cmd->names[index + 1], O_CREAT | O_APPEND | O_WRONLY, 0666);
		if (fd > 0)
		{
			dup2(fd, 1);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	case 'e':
		fd = open(cmd->names[index + 1], O_CREAT | O_EXCL | O_RDWR, 0666);
		if (fd > 0)
		{
			dup2(fd, 2);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	case 'f':
		fd = open(cmd->names[index + 1], O_CREAT | O_TRUNC | O_WRONLY, 0666);
		if (fd > 0)
		{
			dup2(fd, 2);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	case 'g':
		fd = open(cmd->names[index + 1], O_CREAT | O_APPEND | O_WRONLY, 0666);
		if (fd > 0)
		{
			dup2(fd, 2);
		}
		else
		{
			perror(cmd->names[index + 1]);
			return 2;
		}
		break;
	default:
		break;
	}
	return 0;
}

int redirect(char *redir, int *pos, set_word *cmd, int length)
{

	int v = 0;
	for (size_t i = 0; i < length; i++)
	{
		v = redirectSortieEntree(redir[i], cmd, pos[i]);
	}
	return v;
}




int countPipe(set_word *cmd)
{
	int n = 0;
	for (int i = 0; i < cmd->nbr; i++)
	{
		if (strcmp(cmd->names[i], "|") == 0)
		{
			n++;
		}
	}
	return n;
}

int closepipe(int *pipe)
{
	if (close(pipe[0]) == -1)
	{
		perror("close");
		exit(1);
	}
	if (close(pipe[1]) == -1)
	{
		perror("close");
		exit(1);
	}
	return 0;
}

int liberercmds(set_word **cmds, int length)
{
	for (size_t i = 0; i < length; i++)
	{
		free_index(cmds[i]);
	}
	return 1;
}


int synchroGlobalJobs(){
	int v=0;
	//sleep(1);
	recupEtatFG(globalJobs->premier);
	if(globalJobs->premier->etat==STOPPED){
		//printf("je suis  en stoppes\n");
		v=1;
		tcsetpgrp(STDIN_FILENO, getpid());
	}

	if(v==0){
		//printf("je ne suis pas en stoppes\n");
		freeJobs(globalJobs->premier->nb);
	}
	return 0;
}


int len_string(char *p){
	int nbr=0;
	for(int i=0;p[i]!='\0';i++){
		if(p[i]!=' '){
			nbr++;
		}
		printf("%c\n",p[i]);
	}
	return nbr;
}

int traitement_pipeline(int nbrpipe,char *line, set_word *cmd, int bg, int fd[2])
{

	
	int v = 0;

	char *newline=NULL;

	if(countSub(cmd)>0){
		//printf("je suis entrer dans traitement cmdsSub\n");
		
		
		newline=traitement_cmdsSub(cmd,line,bg);
		//printf("new line generé %s\n",newline);
		set_word * tm=cons_index(newline);
		nbrpipe=countPipe(tm);
		free_index(tm);

	}

	int pipes[nbrpipe][2];

	int pgid=0;
	
	if(nbrcmdSub>0){
		pgid=globalJobs->premier->groupepid;

	}

	for (size_t i = 0; i < nbrpipe; i++)
	{
		if (pipe(pipes[i]) == -1)
		{
			perror(line);
		}
	}


	// faire un tableau de sous cmds
	set_word *cmds[nbrpipe + 1];
	int j = 0;
	char tmp[PATH_MAX];
	int nbrcommande = 0;


	if(newline==NULL){
		sprintf(tmp, "%s", line);
	}else{
		sprintf(tmp, "%s", newline);
	}
	
	char *strToken = strtok(tmp, "|");
	while (strToken != NULL)
	{
		char cmd[100];
		sprintf(cmd, "%s", strToken);
		//printf("cmd generer par strtok %s\n",strToken);
		
		cmds[j] = cons_index(cmd);
		j++;
		strToken = strtok(NULL, "|");

	}
	//printf(" le nombre de j %d \n",j);
	//printf("nbrpipe %d\n",nbrpipe);

	nbrcommande=j;

	if(nbrcommande<nbrpipe+1){
		v=1;
		goto error;
		
	}
	// on analyse les lexicographie de chaque cmd 
	// si chaque commande finisse bien par un caractere different des symboles speciale 

	for(int i=0;i<nbrcommande;i++){
		if(pos_caractere_special(cmds[i],cmds[i]->nbr-1)!=cmds[i]->nbr){
			//printf("à l'intérieur de la analyse lexi\n");
			v=1;
			goto error;
			
		}
	}

	
	// on traitement les commandes
	
	int pid;
	for (size_t i = 0; i < nbrcommande; i++){

		//printf("je suis entrée dans la boucke de creation de commande \n");
		if ((pid = fork()) == 0)
		{
			v = redirect_cmdPipe(cmds[i], i, nbrcommande);
			int pos = pos_caractere_special(cmds[i], 0);
			if (pos != cmd->nbr)
			{
				set_word *cmdtemp = truncSet(cmds[i], pos);
				free_index(cmds[i]);
				cmds[i] = cmdtemp;
			}
			for (size_t j = 0; j < nbrpipe; j++)
			{
				if (i == 0)
				{
					if (j == 0)
					{
						if (close(pipes[j][0]) < 0)
						{
							perror("close");
						}
						int tmp = dup2(pipes[j][1], STDOUT_FILENO);
						if (tmp < 0)
						{
							perror("dup");
							exit(1);
						}
					}
					else
					{
						
						closepipe(pipes[j]);
					}
				}
				else if (i == (nbrcommande - 1))
				{
					if (j != (nbrpipe - 1))
					{
						closepipe(pipes[j]);
					}
					else
					{
						if (close(pipes[j][1]) < 0)
						{
							perror("close");
							exit(1);
						}
						dup2(pipes[j][0], STDIN_FILENO);
						if (fd != NULL)
						{
							close(fd[0]);
							dup2(fd[1], STDOUT_FILENO);
						}
					}
				}
				else
				{

					if (j != i && j != (i - 1))
					{
						closepipe(pipes[j]);
					}
					else
					{
						if (j == i)
						{

							if (close(pipes[j][0]) < 0)
							{
								perror("close");
								exit(1);
							}
							int tmp = dup2(pipes[j][1], STDOUT_FILENO);
							if (tmp < 0)
							{
								perror(cmds[i]->names[0]);
								exit(1);
							}
						}
						if (j == (i - 1))
						{
							if (close(pipes[j][1]) < 0)
							{
								perror("close");
								exit(1);
							}
							int tmp = dup2(pipes[j][0], STDIN_FILENO);
							if (tmp < 0)
							{
								perror(cmds[i]->names[0]);
								exit(1);
							}
						}
					}

				}
			}
			
			
			v = code_fils(cmds[i], bg, pgid);

			exit(v);
		}
		else
		{
			if (i == 0)
			{
				if(nbrcmdSub==0){
					add_Job(cmd, cmds[i], pid);
					pgid=pid;

				}else{
					add_process(globalJobs->premier,pid,cmds[i]);
				}
				
			}
			else
			{
				add_process(globalJobs->premier, pid, cmds[i]);
			}
		}
	}
	
	
 error:
	for (size_t j = 0; j < nbrpipe; j++)
	{
		closepipe(pipes[j]);
	}
	if(newline!=NULL){
		free(newline);
	}
	liberercmds(cmds, nbrcommande);
	return v;
}


int countSub(set_word *cmd)
{
	int n = 0;
	for (int i = 0; i < cmd->nbr; i++)
	{
		if (strcmp(cmd->names[i], "<(") == 0 )
		{
			n++;
		}
		
	}
	return n;
}

char * cmdSub(set_word * cmd,int deb,int fin,int bg){
	char *arg=malloc(PATH_MAX);
	assert(arg!=NULL);

	char newline[100];
	newline[0]='\0';

	for(int i=deb+1;i<fin;i++){
		strcat(newline,cmd->names[i]);
		if(i!=(fin-1)){
			strcat(newline," ");
		}
	}

	//printf("cmd sub %s\n",newline);

	int pipe1[2];
	if(pipe(pipe1)<0){
		free(arg);
		return NULL;
	}


	int pid2=0;
	int pgid=0;

	if(nbrcmdSub==0){
		pgid=0;
	}else{
		pgid=globalJobs->premier->groupepid;
	}
	if((pid2=fork())==0){
		close(pipe1[0]);
		dup2(pipe1[1],STDOUT_FILENO);
		//printf("fils nouveau pid creer %d\n",getpid());
		set_word * cmd2=cons_index(newline);

		int nbrpipe=countPipe(cmd2);
		int v=0;
		if(nbrpipe==0){
			v=code_fils(cmd2,bg,pgid);
		}else{
			v=traitement_pipeline(nbrpipe,newline,cmd2,bg,NULL);
		}
		
		
		
		exit(v);
	}

	set_word *cmdsub=cons_index(newline);

	if(nbrcmdSub==0){
		add_Job(cmd,cmdsub,pid2);
		
	}else{
		add_process(globalJobs->premier,pid2,cmdsub);
	}

	free_index(cmdsub);
	//printf("le groupe de proccesus en avant plan est de pid %ld \n",getpid());

	close(pipe1[1]);
	if(tcsetpgrp(STDIN_FILENO, getpid())<0){
		return NULL;
	}
	//printf("pipe creer %d\n",pipe1[0]);
	sprintf(arg,"/proc/%d/fd/%d",getpid(),pipe1[0]);
	tabfdopen[nbrfdopen]=pipe1[0];
	nbrfdopen++;
	nbrcmdSub++;
	//printf("arg :%s\n",arg);
	return arg;

	
	
}

void libererfdopen(){
	if(nbrfdopen>0){
		for(int i=0;i<nbrfdopen;i++){
			close(tabfdopen[i]);
		}
		nbrfdopen=0;

	}
}


char * traitement_cmdsSub(set_word *cmd,char *line,int bg){

	
	char newcmd[PATH_MAX];
	newcmd[0]='\0';
	char arg[cmd->nbr][100];
	sprintf(arg[0],"%s",cmd->names[0]);

	for(int i=1;i<cmd->nbr;i++){
		sprintf(arg[i], " ");
	}


	for(int i=1;i<cmd->nbr;i++){
		if(strcmp(")",cmd->names[i])==0){
			continue;
		}else if (strcmp("<(",cmd->names[i])==0)
		{
			int j=pos_caractere_special(cmd,i+1);
			while(strcmp(")",cmd->names[j])!=0){
				j=pos_caractere_special(cmd,j+1);
			}
			char * tmp=cmdSub(cmd,i,j,bg);
			if(tmp==NULL){
				return NULL;
			}
			sprintf(arg[i+1],"%s",tmp);
			free(tmp);
			i=j;

		}else{
			sprintf(arg[i],"%s",cmd->names[i]);
		}
		
	}
	for(int i=0;i<cmd->nbr;i++){
		strcat(newcmd,arg[i]);
		if(i!=(cmd->nbr-1)){
			strcat(newcmd," ");
		}
	}

	set_word *newcmdset=cons_index(newcmd);
	char *s=toString(newcmdset);
	free_index(newcmdset);
	return s;

}

int recup_line(char *line)
{
	int v;
	if (strlen(line) == 0)
	{
		return 0;
	}
	// le commande est devenu un ensemble de mot
	// enregistré dans la structure set_word

	set_word *cmd = cons_index(line);
	// pos_caractère_special envoie l'indice du caractère si on le trouve
	// sinon le nombre de mot : cmd->nbr
	// tmp = pos_caractere_special(cmd, 0);

	// test si c'est une commande en arriere-plan
	int bg = 0;

	if ((bg = est_commnde_fg(cmd)))
	{

		// printf("je suis là\n");
		free(cmd->names[cmd->nbr]);
		free(cmd->names[cmd->nbr - 1]);
		cmd->names[cmd->nbr - 1] = NULL;
		cmd->nbr--;
	}

	
	
	
	int nbrpipe = countPipe(cmd);
	

	if (nbrpipe == 0)
	{	
		if(countSub(cmd)>0){
			char * l=traitement_cmdsSub(cmd,line,bg);
			set_word *c=cons_index(l);
			//printf("est ce que bg %d\n",bg);
			v=traitement_commande(c,bg);
			free(l);
			free_index(c);
		}else{
			v = traitement_commande(cmd, bg);

		}

		if(v==2){
			errno=1;
			perror(line);
			return 1;
		}
		
	}else{
		//printf("je suis devant traitement pipeline\n");
		v=traitement_pipeline(nbrpipe,line,cmd,bg,NULL);
		if(v!=0){
			errno=1;
			perror(line);
			return 1;
		}else{
			
			synchroGlobalJobs();
			
		}
		
		
	}
	nbrcmdSub=0;
	
	if (!bg)
	{
		tcsetpgrp(STDIN_FILENO, getpid());
	}
	libererfdopen();
	free_index(cmd);
	
	
	return v;
}

int pos_caractere_special(set_word *cmd, int pos)
{
	for (size_t i = pos; i < cmd->nbr; i++)
	{
		if (strcmp(cmd->names[i], ">") == 0 ||
			strcmp(cmd->names[i], "<") == 0 ||
			strcmp(cmd->names[i], ">|") == 0 ||
			strcmp(cmd->names[i], ">>") == 0 ||
			strcmp(cmd->names[i], "2>") == 0 ||
			strcmp(cmd->names[i], "2>|") == 0 ||
			strcmp(cmd->names[i], "2>>") == 0 ||
			strcmp(cmd->names[i], "|") == 0 ||
			strcmp(cmd->names[i], "&") == 0 ||
			strcmp(cmd->names[i], "<(") == 0 ||
			strcmp(cmd->names[i], ")") == 0
		)
		{
			return i;
		}
	}
	// s'il n'existe pas de caractère special
	return cmd->nbr;
}
