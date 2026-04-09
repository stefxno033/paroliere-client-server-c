#compolatore da usare
CC = gcc 

#-g per debug -wall per avvisi
CFLAGS = -Wall -g

#Nomi eseguibili da creare
SERVER = paroliere_srv
CLIENT = paroliere_cl

#File sorgenti
SERVER_SRCS = server.c matrice.c macro.c
CLIENT_SRCS = client.c macro.c

SERVER_OBJS = $(SERVER_SRCS:.c=.o)
CLIENT_OBJS = $(CLIENT_SRCS:.c=.o)


# Regole per compilare il programma
all: $(SERVER) $(CLIENT)

$(SERVER): $(SERVER_OBJS)
	$(CC) $(SERVER_OBJS) -o $(SERVER)

$(CLIENT): $(CLIENT_OBJS)
	$(CC) $(CLIENT_OBJS) -o $(CLIENT)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(SERVER_OBJS) $(CLIENT_OBJS) $(SERVER) $(CLIENT)
