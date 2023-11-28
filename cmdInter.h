#ifndef CMDINTER_H
#define CMDINTER_H

#include "necessaryBib.h"
#include "lastRV.h"
#include <readline/readline.h>
#include <readline/history.h>
#include "setword.h"

extern char *repCourant;
extern char *precRepTravail;

extern char * nom_repertoire_courant(char *);
extern int estRacine(char *);
extern int process_dir(char *,char *);
extern char *construirePath();
extern int pwd();
extern int cd(char *);
extern int majlastVR(int);
extern int afficheLastVR(); 
extern void freelastVR();
extern int myexit(char *);
extern int estCommandeInter(char *);
extern void majrepcourant();
#endif