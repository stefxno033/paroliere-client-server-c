#ifndef macro_h //header guard, costante che determina se il file è stato già preso o no
#define macro_h
#include <time.h> //per la random e tempo
#include <ctype.h> //per passare da minusculo a maiuscolo
#include <stdio.h>    // permette di usare scanf printf etc ...
#include <stdlib.h>   // conversioni stringa/numero exit() etc ...
#include <stdbool.h>  // gestisce tipo bool (per variabili booleane)
#include <assert.h>   // permette di usare la funzione assert per fare test del codice asser(condizione)
#include <string.h>   // funzioni di confronto/copia/etc di stringhe 
#include <unistd.h>  // per funzioni di sistema come sleep, fork, getpid, ecc.
#include <fcntl.h>  //// per la gestione dei file (apertura, lettura, scrittura, ecc.)
#include <errno.h>  // per la gestione degli errori di sistema
#include <sys/types.h> // per la definizione di tipi di dati come pid_t, off_t, ecc
#include <sys/stat.h> //struttura stat e implementazione
#include <sys/socket.h> //per usare i socket
#include <sys/wait.h> //per usare la wait (tipo wait() aspetto terminazione di un processo) 
#include <arpa/inet.h> //indirizzi IP
#include <pthread.h> //gestione dei thread
#include <getopt.h> //per gestire parametri linea di comando
#include <signal.h> //gestione segnali

//vlori del campo type
#define MSG_OK 'K'
#define MSG_ERR 'E'
#define MSG_REGISTRA_UTENTE 'R'
#define MSG_MATRICE 'M'
#define MSG_TEMPO_PARTITA 'T'
#define MSG_TEMPO_ATTESA 'A'
#define MSG_PAROLA 'W'
#define MSG_PUNTI_FINALI 'F'
#define MSG_PUNTI_PAROLA 'P'
#define MSG_SERVER_SHUTDONW 'B'
#define MSG_POST_BACHECA 'H'
#define MSG_SHOW_BACHECA 'S'
#define MSG_CANCELLA_UTENTE 'D'
#define MSG_LOGIN_UTENTE 'L'

#define n 4 //grandezza matrice
#define MAX_NUM_CLIENTS 32 //max client connessi
#define MAX_PROMPT1_LENGHT 15 //max lunghezza primo prompt
#define MAX_PROMPT2_LENGHT 10 //max lunghezza secondo prompt 10 + 1 di \n
#define MAX_PROMPT_LENGHT 133 //128 + 1 spazio + 3 msg + 1 fine 
#define MAX_PROMPT_BACHECA 128
#define GRANDEZZA_ALFABETO 26 //per trie
#define BYTE_LETTI 50
#define MAX_P_LENGTH 17 //16 + \n
#define DURATA_PAUSA 30


#define BUF_SIZE 1024
#define SMALL_BUF_SIZE 20
#define MODE 0644 //Permessi

//colori
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define BLUE    "\033[34m"
#define BOLD    "\033[1m"
#define GOLD    "\033[93m"
#define BIANCO  "\033[97m"

//implementazione di un nodo del Trie
typedef struct TrieNode{
    struct TrieNode* children[GRANDEZZA_ALFABETO]; 
    int ultima_lettera;  //vale 1 se il nodo è l'ultima lettera di una parola
} TrieNode;

typedef struct //ordinata in questo modo per evitare il padding
{
    unsigned int length; //numero dei dati significativi all'interno di data, 0 se data non è significativo
    char type; //tipo vedi sopra
    char* data; //stringa contenente il messaggio di risposta

} Messaggio;

typedef struct Coda_punteggi{
    char* nome_utente;
    int punteggio;
    struct Coda_punteggi* next;

}Coda_punteggi;

typedef struct Coda_utenti{
    char* nome_utente;
    int occupato; //se il nome è in uso
    struct Coda_utenti* next;

}Coda_utenti;


typedef struct {
    int client_fd;                
    //pthread_mutex_t lock;  messa globale
    TrieNode* root; //root della trie del dizionario
    int indice; //indica posizione del client nella mappa dei client attivi
} ArgomentiT;



/*typedef struct {
    char* file_matrice;
} ArgomentiM;
*/
/*typedef struct{
    int client_fd;
} ArgomentiC;
*/



//extern bool pausa;
extern pthread_mutex_t mutex_coda_p; //gestione race contidions per coda punteggi
extern pthread_mutex_t mutex_coda_u; //gestione race contidions per coda utenti
extern pthread_mutex_t mutex_utenti; //gestione race contidions per numero di utenti
extern pthread_mutex_t mutex_matrix;   //gestione race contidions per matrice
extern pthread_mutex_t mutex_client_r;  //gestione race contidions per mappa client registrati
extern pthread_mutex_t mutex_client_a; //gestione race contidions per mappa client attivi
extern pthread_mutex_t mutex_bacheca; //gestione race contidions per bacheca
extern pthread_mutex_t mutex_file_log; //gestione race contidions per file log

extern TrieNode* root; //redice per trie
extern int durata_partita; //variabile globale durata partita
extern int tempo_disconnessione; //variabile globale tempo di disconnessione
extern char** matrix; //puntatore globale alla matrice inizializzata nella macro

extern time_t tempo_inizio; //tempo di inizio
extern time_t* ultimo_messaggio; //vettore tempi ultimi messaggi
 
extern Coda_punteggi* coda_p; //coda punteggi per scorrer
extern Coda_utenti* coda_utenti; //coda nomi utenti registrati
extern int nomi_registrati;  //numero nomi registrati
extern volatile sig_atomic_t pausa; //variabile atomic per pausa
extern volatile sig_atomic_t disconessione; //variabile atomic per disconnessione
extern pthread_t gestore[MAX_NUM_CLIENTS]; //array di thread per client
extern pthread_t scorrer; //thread scorrer

extern char msg_finale[BUF_SIZE]; //char dove salvare classifica
extern char* bacheca; //bacheca
extern int client_fd[MAX_NUM_CLIENTS]; //array file desciptor client connessi
extern int* client_r; //mappa client registrati
extern int* client_a; //mappa client attivi
extern int client_attivi; //numero client attivi
extern int server_fd; //file descriptor server
extern int numero_messaggi; //numero messaggi inseriti nella bacheca

extern int log_fd; //file descriptor del log
extern char* file_matrix_buffer; //buffer per il file della matrice
extern int iteratore_file; //intero per scorrere file

//per chiamate di sistema
#define SYSC(v,c,m) \
if((v=c)==-1){perror(m);exit(errno);}

#define SYSCN(v,c,m) \
if((v=c)==NULL){perror(m);exit(errno);}



void genera_cella_random(int i , int j /*, int lPtr*/); //funzione che genera cella random
void genera_cella_file(int i , int j /*, int lPtr*/ , char x); //funzione che genera cella da file 
void crea_matrice(); //funzione che crea matrice
void visualizza_matrice(); //funzione che visualizza matrice
void server(char* nome_server , int porta_server , TrieNode* root , int seed , char* file_matrice); //funzione server
int client(char* nome_server , char* porta_server); //funzione client
void client_close(int client_fd); //funzione chiusura client
void genera_log(Messaggio m , int stream_fd); //funzione genera log
int check_word(char* string); //per controllare il nome utente per registrarsi
bool check_qu(char* string); //funzione per controllare che nell'input non sia presente qu
void genera_messaggio(int stream_fd , char type , unsigned int length , char* data); //genera messaggio
Messaggio ricevi_messaggio(int stream_fd); //ricevi messaggio
void check_malloc(void* ptr); //controllo malloc
bool string_in_array(char** arr, char* str , int length); //controlla se una stringa è in un array
void invia_matrice_plus(int stream_fd); //invia matrice + tempo

void* server_function(void*arg); //funzione thread associato al client
void* gestore_matrici_function(); //funzione che gestisce tempo e matrice
void* scorrer_function(/*void*arg*/); //scorrer crea msg finale
void* controllore_function(/*void* arg*/); //funzione del client che riceve messaggi
void* timer_function(void *arg); //funzione che gestisce i tempi di disconnessione

bool valide(int i , int j , bool visitati[n][n] , char* parola , int k); //vede se il carattere visitato è valido
void dfs(int i , int j , bool visitati[n][n] , char* parola , int k , bool* trovata ,int direzioni[8][2]); //ricerca dfs parola



void sigusr1_handler(int sig); //handler segnale sigusr1
void sigint_handler(int sig); //handler segnale sigint
void timer_handler(int sig); //handler segnale sigusr2

//funzione trie
TrieNode* create_node();
void insert(TrieNode* root,  char* word);
int search(TrieNode *root,  char *word);
void freeTrie(TrieNode *root);

//funzioni per push nela lista dei punteggi
void push_p(char* nome_utente , int punteggio);
char* pop_p(Coda_punteggi* current);
void visita_lista(Coda_punteggi* head);

//funzioni per coda utenti
void push_u(char* name);
void pop_u(char * name);
int string_in_coda_u(char* str);
int string_in_coda_u_login(char* str); //caso di login 
void string_in_coda_u_notlogin(char* str); //caso di cancella utente

//funzioni di pulizia
void free_coda_punteggi(Coda_punteggi* head);
void free_coda_utenti(Coda_utenti* head);

#endif
