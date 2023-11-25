CC=gcc
CFLAGS=-Wall
DEBUG= -g
DEPS=lastRV.h necessaryBib.h setword.h
LIBS=-lreadline -ltinfo
OBJET=cmdInter.o setword.o
EXEC= cmdInter

  
all :$(EXEC)

%.o: %.c $(DEPS)
	$(CC) $(CFLAGS) -c $< 

cmdInter: $(OBJET) 
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)
clean :
	rm -rf $(EXEC) *.o