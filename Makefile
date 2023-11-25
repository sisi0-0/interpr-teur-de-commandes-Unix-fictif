CC=gcc
CFLAGS=-Wall
DEBUG= -g
DEPS=lastRV.h necessaryBib.h setword.h
LIBS=-lreadline 
OBJET=jsh.o cmdInter.o setword.o
EXEC= jsh

  
all :$(EXEC)

%.o: %.c $(DEPS)
	$(CC) $(CFLAGS) -c $< 

jsh: $(OBJET) 
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
clean :
	rm -rf $(EXEC) *.o