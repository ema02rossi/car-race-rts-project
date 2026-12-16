#Makefile per il progetto

CC = gcc      #macro per il compilatore
CFLAGS = -L. -lm -O3 -ffast-math  #flag per l'istruzione di compilazione
BINARY = main  #eseguibile finale da lanciare  
DEPENDS = ptask.h graphic.h physical.h globals.h   #libreria da includere           
SOURCES = main.c ptask.c physical.c graphic.c globals.c  # file sorgente
OBJECTS = $(SOURCES:.c=.o)  # file oggetto

#all: $(BINARY)

# Regola per creare i file oggetto
%.o: %.c $(DEPENDS)
	$(CC) -c -o $@ $< $(CFLAGS)

# Regola per creare l'eseguibile finale
$(BINARY): $(OBJECTS) 
	$(CC) -o $(BINARY) $(OBJECTS) $(CFLAGS) `allegro-config --libs`

# Regola per pulire i file oggetto e l'eseguibile
clean:
	rm -f $(OBJECTS) $(BINARY)

#.PHONY: all clean
