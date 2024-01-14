Architecture Logicielle:
	jsh.c constitue le programme principal, dans un premier temps il sert affichier le prompt et prendre les commandes entrées, celles-çi sont ensuite traitées dans le programme setword.c, qui gère les chaines de caractères pour permettre une utilisation plus simples de celles-çi.
	jsh.c regarde ensuite si la commande est une commande interne, si c'est le cas, elle est gérée dans le programme cmdInter.c ; Pour gérer les jobs on utilise la classe job.c pour centraliser leurs utilisation et leurs informations, pour pouvoir facilement les gérer.

Structures de données:
	Le programme job possède une structure noeudPid avec la valeur, l'état et les fils d'un processus. Un noeudPid fait partie d'une structure arboPid possèdant un noeudPid en racine et qui pointe également vers une autre structure arboPid,
	ce qui sert pour la structure listArbPid, qui agit comme une liste d'arbres de pid.
	Il y a également une structure job, qui possède un numéro de processus, une liste d'arbre de pid de processus, l'etat du processus, les chaines de caractères qui correspondent a la commande qui a appeler le processus,
	le pid, et enfin un pointeur vers une autre structure job. Il y a également la structure Globaljob qui contient le nombres total de job, et la référence du premier et dernier job.
	
	Le programme set_word possède une Structure set_word qui contient un tableau de chaines de caractères, ainsi que la taille de ce tableau, ce qui sert pour segmenter et exploiter les commandes.

Algorithmes:
	La classe job possède plusieurs algorithmes:- add_Job(set_word ,set_word,pid_t) :  Permet de créer et d'ajouter un nouveau job à la liste de jobs. Le premier set_word* est la commande principale lancée par le job et la deuxième set_word * est la commande exécuté par le premier processus.
	
											    - recupEtat(void) :  Met a jour tous les états des jobs.
											    
											    - mykill (int jp,int sig) : Envoie un signal sig au job de numéro jp.
											    
											    - affiche_Jobs(void) : Permet d’afficher les jobs qui ont changé d’état et de libérer les jobs terminés.
											    
    La classe jsh possède plusieurs algorithmes:- char redirection_char(set_wordcmd, int pos) : Analyse une commande qui possède une redirection, détermine a quoi elle correspond, et renvoie un caractère qui correspond a cette redirection particulière.
    
                                                - redirectSortieEntree(char redir, set_word *cmd, int index) : Permet de rediriger une commande cmd, avec la redirection apropriée indiquée par le caractère redir.
                                                
    											- traitement_pipeline(int nbrpipe,char *line, set_word *cmd, int bg, int fd[2]) : Permet de gérer les commandes qui possèdes un ou plusieurs pipes.
    											
    											- recup_line(char *line) : Transforme line en une structure set_word.