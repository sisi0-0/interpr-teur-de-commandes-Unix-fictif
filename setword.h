#ifndef SETWORD_H
#define SETWORD_H
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stddef.h>



typedef struct set_word{
  int nbr; 
  char **names;
  
}set_word;

extern int name_len( char *path);
extern set_word* cons_index(const char *);
extern void print_index(set_word *);
extern void free_index(set_word *);
extern char *extract_name(char *,int *);
extern size_t len_path(set_word *);
extern char *toString(set_word *);
extern set_word* copie_set(set_word *);
extern set_word* truncSet(set_word *src,size_t nb);

#endif
