#include "job.h"
#include "necessaryBib.h"

static char *etat[] = {"Running", "Done", "Stopped", "Detached", "Killed"};

Globaljob *globalJobs = NULL;

void libererfdopen(job *t);

// voir comment ajouter les enfants
noeudPid *add_NoeudPid(pid_t p, int nbEnfant)
{
	noeudPid *noeud = malloc(sizeof(noeudPid));
	if (noeud == NULL)
	{
		perror("add Noeud Pid : ");
		exit(1);
	}
	noeud->val = p;
	if (nbEnfant > 0)
	{
		noeud->nbr_children = nbEnfant;
		noeud->childrens = malloc(nbEnfant * sizeof(noeudPid *));
		if (noeud->childrens == NULL)
		{
			perror("add noeud pid");
			exit(1);
		}
	}
	else
	{
		noeud->nbr_children = 0;
		noeud->childrens = NULL;
	}
	return noeud;
}

void add_process(job *target, pid_t pid, set_word *cmd)
{

	arboPid *curr = target->listpid->premier;

	while (curr->suiv != NULL)
	{
		curr = curr->suiv;
	}
	noeudPid *noeud = add_NoeudPid(pid, 0);
	noeud->cmd = copie_set(cmd);
	curr->suiv = initArboPid(noeud);
}

void freeNoeud(noeudPid *no)
{
	// puts("dans free noeud");
	if (no == NULL)
		return;
	/*if(no->childrens==0){
		free(no);
		return;
	}*/
	// printf("nb children %d\n", no->nbr_children); // nombre d'enfant anormal 32 000
	/*for (size_t i=0; i < no->nbr_children; i++){
		freeNoeud(no->childrens[i]);
	}*/
	// printf("noeud : %p\n", no);

	// printf("avant printf\n");
	/// printf("no->cmd %p\n",no->cmd);
	free_index(no->cmd);
	free(no);
	// puts("fin free noeud");
}

arboPid *initArboPid(noeudPid *no)
{
	arboPid *a = malloc(sizeof(arboPid));
	a->racine = no;
	a->suiv = NULL;
	return a;
}

void freeArb(arboPid *arb)
{
	if (arb->racine != NULL)
		freeNoeud(arb->racine);
	free(arb);
}

// besoin de la fonctionnamité des pipe
listArbPid *initListArbPid(pid_t p, set_word *cmd)
{
	listArbPid *tmp = malloc(sizeof(listArbPid));
	noeudPid *no = add_NoeudPid(p, 0);

	if (tmp == NULL)
	{
		perror("init List Arb PID : ");
		exit(1);
	}

	tmp->premier = initArboPid(no);
	tmp->premier->racine->cmd = copie_set(cmd);
	// printf("copie dans initList A :%p\n",tmp->premier->racine->cmd);

	return tmp;
}

void freeList(listArbPid *li)
{
	arboPid *tmp = li->premier;
	while (tmp != NULL)
	{
		li->premier = tmp->suiv;
		if (tmp != NULL)
			freeArb(tmp);
		tmp = li->premier;
	}
	free(li);
}

void add_Job(set_word *cmdprincipale, set_word *cmd, pid_t p)
{
	job *j = malloc(sizeof(job));
	if (j == NULL)
	{
		perror("addJob :");
		exit(1);
	}
	set_word *copie = copie_set(cmdprincipale);
	// printf("original dans JOB %p \n",cmdprincipale);
	// printf("copie dans add jOB %p\n",copie);
	j->cmd = copie;
	j->suiv = NULL;
	j->etat = RUNNING;
	j->groupepid = p;
	j->nbrfdopen=0;
	j->listpid = initListArbPid(p, cmd);

	if (globalJobs == NULL)
	{
		globalJobs = malloc(sizeof(Globaljob));
		if (globalJobs == NULL)
		{
			perror("malloc initglobalJObs");
		}
		globalJobs->nbJobs = 1;

		j->nb = globalJobs->nbJobs;

		globalJobs->premier = j;
		globalJobs->dernier = j;
	}
	else
	{
		globalJobs->nbJobs++;
		j->nb = globalJobs->nbJobs;
		if (globalJobs->premier == NULL)
		{
			globalJobs->premier = j;
			globalJobs->dernier = j;
		}
		else
		{
			j->suiv = globalJobs->premier;
			globalJobs->premier = j;
		}
	}
	globalJobs->premier->etatchange = 1;
	// affiche(j);
}

void freeJobs(int n)
{ // segemtation fault
	job *tmp = globalJobs->premier;
	job *previous = NULL;
	if (tmp->nb == n)
	{
		globalJobs->premier = globalJobs->premier->suiv;
		// printf("LE PREMIER ELEMENT DE GLOBALJOB %p\n",globalJobs->premier);
	}
	while (tmp->suiv != NULL && tmp->nb != n)
	{
		previous = tmp;
		tmp = tmp->suiv;
	}
	globalJobs->nbJobs--;
	if (previous != NULL)
	{
		previous->suiv = tmp->suiv;
	}
	if (globalJobs->dernier == tmp)
	{
		globalJobs->dernier = previous;
	}
	free_index(tmp->cmd);
	freeList(tmp->listpid);
	free(tmp);
}

void freeGlobaljobs()
{
	job *tmp = globalJobs->premier;
	while (tmp != NULL)
	{
		globalJobs->premier = tmp->suiv;
		freeJobs(tmp->nb);
		tmp = globalJobs->premier;
	}
	free(globalJobs);
}
void affiche_Jobs()
{
	if (globalJobs == NULL || globalJobs->nbJobs == 0)
	{
		return;
	}
	job *tmp = globalJobs->premier;
	int change = 0;
	while (tmp != NULL)
	{
		job *suiv = tmp->suiv;
		if (tmp->etatchange)
		{
			change = 1;
			if(tmp->etat==STOPPED){
				dprintf("\n",STDERR_FILENO);
			}
			affiche(tmp, STDERR_FILENO);
		}
		tmp = suiv;
	}
	if (change)
		libererJobsFinished(globalJobs);
}

void recupEtatjob(job *j)
{
	//printf("Dans recupEtatJob %s\n", j->cmd->names[0]);
	int status = 0;
	arboPid *curr = j->listpid->premier;
	int tabetat[10];
	int i = 0;
	enum etat e;
	//printf("je suis là\n");
	while (curr != NULL)
	{
		pid_t pidtemp = curr->racine->val;
		int statut = 0;
		int v=0;
		if ((v=waitpid(pidtemp, &status, WUNTRACED | WNOHANG | WCONTINUED)) > 0)
		{
			tabetat[i] = getEtat(status);
			//printf("%s\n", etat[tabetat[i]]);
			i++;
		}else if(v==0){
			tabetat[i] = j->etat;
			//printf("%s\n", etat[tabetat[i]]);
			i++;
		}else{
			//perror("wait");
		}
		
		curr = curr->suiv;
	}
	if (i > 0)
	{
		e = tabetat[0];
		for (int j = 0; j < i; j++)
		{
			if (e < tabetat[j])
			{
				e = tabetat[j];
				break;
			}
		}
		//printf("nouvelle etat %s\n", etat[e]);
		if(j->etat!=e){
			j->etatchange=1;
		}
		j->etat = e;
		
	}

	//printf("\n");
}
void recupEtat()
{
	// printf("Dans recup Etat\n");
	if (globalJobs == NULL)
	{
		return;
	}
	job *tmp = globalJobs->premier;
	while (tmp != NULL)
	{
		job *suiv = tmp->suiv;
		recupEtatjob(tmp);
		tmp = suiv;
	}
}

int affiche(job *tmp, int fd)
{
	char res[PATH_MAX];
	tmp->etatchange = 0;

	char couleur[20];
	if (fd == STDOUT_FILENO)
	{
		res[0] = '\0';
		sprintf(couleur, "[%d]\t", tmp->nb);
	}
	else
	{
		sprintf(res, "\001");
		sprintf(couleur, "\033[33m[%d]\033[00m\t", tmp->nb);
	}

	strcat(res, couleur);
	char buf[20];
	sprintf(buf, "%d", tmp->groupepid);
	strcat(res, buf);
	strcat(res, "\t");
	strcat(res, etat[tmp->etat]);
	strcat(res, "\t");
	char str[PATH_MAX];
	sprintf(str, "%s", tmp->cmd->names[0]);
	// printf("%s\n",tmp->cmd->names[0]);
	for (size_t i = 1; i < tmp->cmd->nbr; i++)
	{
		strcat(str, " ");
		strcat(str, tmp->cmd->names[i]);
	}
	// printf("%s\n",str);
	strcat(res, str);
	if (fd != STDOUT_FILENO)
	{
		strcat(res, "\002");
	}
	dprintf(fd, "%s\n", res);
	return 0;
}

enum etat getEtat(int status)
{

	if (WIFEXITED(status))
	{
		return DONE;
	}
	else if (WIFSTOPPED(status))
	{
		return STOPPED;
	}
	else if (WIFSIGNALED(status))
	{
		switch (WTERMSIG(status))
		{
		case SIGTERM:
		case SIGKILL:
			return KILLED;
		}
	}
	else if (WIFCONTINUED(status))
	{
		return RUNNING;
	}
	return 0;
}

int majJob(job *j)
{
	int status = 0;
	if (waitpid(j->groupepid, &status, WUNTRACED | WNOHANG | WCONTINUED) > 0)
	{
		j->etat = getEtat(status);
		j->etatchange = 1;
	}
	return 0;
}
int myjobs(int j, char *op)
{
	int vr = 0;
	if (globalJobs == NULL || globalJobs->premier == NULL)
	{
		return 0;
	}
	if (globalJobs->premier->nb < j)
	{
		puts("ce numéro de jobs n'exite pas");
		return 1;
	}
	job *tmp = globalJobs->premier;
	if (j != 0)
	{
		while (tmp != NULL && j != tmp->nb)
		{
			tmp = tmp->suiv;
		}
		if (j == tmp->nb)
		{
			vr = affiche(tmp, STDOUT_FILENO);
		}
	}
	else
	{

		job *jtab[globalJobs->nbJobs];
		int pos = 0;

		while (tmp != NULL && globalJobs->dernier->nb != tmp->nb)
		{
			jtab[pos] = tmp;
			pos++;
			tmp = tmp->suiv;
		}
		if (tmp != NULL)
		{
			jtab[pos] = tmp;
		}

		// affichage de jobs

		for (size_t i = 0; i < globalJobs->nbJobs; i++)
		{
			vr = affiche(jtab[pos - i], STDOUT_FILENO);
		}
	}

	libererJobsFinished(globalJobs);
	return vr;
}

job *rechercheJob(int jp)
{
	job *tmp = globalJobs->premier;
	if (tmp == NULL)
	{
		// puts("Probleme d'allocation dans majJob : globalJobs->premier->suiv ==NULL");
		return NULL;
	}
	if (estPid(jp))
	{
		pid_t pid = tmp->groupepid;

		while (tmp != NULL && pid != jp)
		{
			tmp = tmp->suiv;
		}

		if (pid == jp)
		{
			return tmp;
		}
	}
	else
	{
		while (tmp != NULL && jp != tmp->nb)
		{
			tmp = tmp->suiv;
		}
		if (tmp->nb == jp)
		{
			return tmp;
		}
	}
	return NULL;
}

void libererJobsFinished(Globaljob *listjobs)
{
	if (listjobs == NULL || listjobs->premier == NULL)
	{
		return;
	}
	job *cur = listjobs->premier;
	job *suiv;
	while (cur != NULL)
	{
		suiv = cur->suiv;
		if (cur->etat == DONE || cur->etat == KILLED)
		{
			libererfdopen(cur);

			freeJobs(cur->nb);
		}
		cur = suiv;
	}
}

int mykill(int jp, int sig)
{
	int vr = 0;
	job *tmp = rechercheJob(jp);
	if (tmp == NULL)
	{
		puts("le job ou le pid n'existe pas");
		puts("veuillez bien écrire la commande kill sous la forme : kill [-sig] %job ou kill [-sig] pid");
		return 1;
	}
	/*if (sig == SIGTERM || sig == SIGINT)
	{
		tmp->etat = KILLED;
		tmp->etatchange=1;
	}
	// sig *= (-1);
	if (sig == SIGTSTP)
	{
		tmp->etat = STOPPED;
		tmp->etatchange=1;
	}*/
	vr = kill(-(tmp->groupepid), sig);
	// puts("fin kill");
	return vr;
}

int estPid(int jp)
{
	return jp > globalJobs->premier->nb;
}

void miseAjourJob()
{
	job *tmp = globalJobs->premier;

	while (tmp != NULL)
	{
		if (tmp->etat == DONE || tmp->etat == KILLED)
		{
			affiche(tmp, STDERR_FILENO);
			freeJobs(tmp->nb);
		}
	}
}

int bg(int jn)
{
	return mykill(jn, SIGCONT);
}

void recupEtatFG(job * j){

	//printf("Dans recupEtatJob %s\n", j->cmd->names[0]);
	int status = 0;
	arboPid *curr = j->listpid->premier;
	int tabetat[10];
	int i = 0;
	enum etat e;
	//printf("je suis là\n");
	while (curr != NULL)
	{
		pid_t pidtemp = curr->racine->val;
		int statut = 0;
		int v=0;
		//print_index(curr->racine->cmd);
		if ((v=waitpid(pidtemp, &status, WUNTRACED | WCONTINUED)) > 0)
		{
			tabetat[i] = getEtat(status);
			//printf("%s\n", etat[tabetat[i]]);
			i++;
			
			
		}else if(v==0){
			tabetat[i] = j->etat;
			//printf("%s\n", etat[tabetat[i]]);
			i++;
		}
		
		curr = curr->suiv;
	}
	if (i > 0)
	{
		e = tabetat[0];
		for (int j = 0; j < i; j++)
		{
			if (e < tabetat[j])
			{
				e = tabetat[j];
				break;
			}
		}
		if(j->etat!=e){
			j->etatchange=1;
		}
		j->etat = e;
		
	}

}

int fg(int jn)
{
	job *j = rechercheJob(jn);
	tcsetpgrp(STDIN_FILENO, j->groupepid);

	int status = 0;

	mykill(jn,SIGCONT);
	/*sleep(1);
	recupEtatjob(j);*/
	recupEtatFG(j);
	//printf("le j->etat est : %s \n",etat[j->etat]);
	if (j->etat == RUNNING)
	{
		recupEtatFG(j);
		//printf("etat : %d\n",j->etat);
	}
	
	if (j->etat == DONE || j->etat == KILLED)
	{
		libererfdopen(j);

		freeJobs(j->nb);

	}
	tcsetpgrp(STDIN_FILENO, getpid());

	return 0;
}
void libererfdopen(job *t){
	if(t->nbrfdopen>0){
		for(int i=0;i<t->nbrfdopen;i++){
			printf("fd ouverte : %d\n",t->fdopen[i]);
			close(t->fdopen[i]);
		}
		t->nbrfdopen=0;
	}
}
