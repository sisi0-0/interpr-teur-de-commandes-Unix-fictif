CC=gcc
CFLAGS=-Wall
DEBUG= -g
DEPS=lastRV.h necessaryBib.h setword.h job.h
LIBS=-lreadline
OBJET=jsh.o cmdInter.o setword.o job.o
EXEC= jsh

  
all :$(EXEC)

%.o: %.c $(DEPS)
	$(CC) $(DEBUG) $(CFLAGS) -c $<

jsh: $(OBJET)
	$(CC) $(DEBUG) $(CFLAGS) -o $@ $^ $(LIBS)
clean :
	rm -rf $(EXEC) *.o
