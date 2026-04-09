#include "macro.h"

//variabili globali
pthread_mutex_t coda_mutex_p = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t coda_mutex_u = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_client_r = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_client_a = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_utenti = PTHREAD_MUTEX_INITIALIZER; //gestione race contidions numero di utenti
pthread_mutex_t mutex_matrix = PTHREAD_MUTEX_INITIALIZER; //inutile
pthread_mutex_t mutex_bacheca = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_file_log = PTHREAD_MUTEX_INITIALIZER;

int durata_partita = 3; //definizone variabile globale per durata partita
int tempo_disconnessione = 4; //definzione variabile globale per tempo disconnessione

char** matrix; //definzione matrice globale creata col suo thread //check 
TrieNode* root; //difinizione primo nodo trie globale

time_t tempo_inizio; //tempo inizio server
time_t* ultimo_messaggio; //tiene conto dei tempi degli ultimi messaggi inviati

Coda_punteggi* coda_p = NULL;
Coda_utenti* coda_utenti = NULL;

volatile sig_atomic_t pausa = 0; // Flag per indicare se siamo in pausa
volatile sig_atomic_t disconessione = 0;


int nomi_registrati;
pthread_t gestore[MAX_NUM_CLIENTS],scorrer;//thread attivi

char msg_finale[BUF_SIZE];
char* bacheca;
int client_fd[MAX_NUM_CLIENTS]; //ARRAY DI CLIENT CONNESSI
int* client_r; //ARRAY DI FLAG PRESENTE O NO
int* client_a;
int client_attivi; //tiene conto dei client attivi
int server_fd;
int numero_messaggi;
int iteratore_file = 0; //iteratore buffer per costruire matrice da file
int log_fd; //file descriptor del log

char* file_matrix_buffer;



//FUNZIONI GENERAZIONE CELLE MATRICE
void genera_cella_random(int i , int j /*, int lPtr*/){
    
    
    //numero random tra 97(a) e 122(z)  //il cast è automatico
    int x = rand()% (122 - 97 + 1) + 97; 
    
        matrix[i][j] = (char)x;
    
}

void genera_cella_file(int i , int j /*, int lPtr*/ , char x){
    //printf("carattere scritto %c nella cella (%d,%d) \n" , x , i , j);
    matrix[i][j] = tolower(x);
    
}


//FUNZIONE GENERA LOG
void genera_log(Messaggio m , int stream_fd){

    int retvalue;
    char buffer_log[BUF_SIZE];

    if(m.length != 0){
            sprintf(buffer_log , "MESSAGGIO : Tipo : %c , Lunghezza : %d , Data : %s , SCRITTO DAL CLIENT : %d \n" , m.type , m.length , m.data , stream_fd);

        }else{
            sprintf(buffer_log , "MESSAGGIO : Tipo : %c , Lunghezza : %d , SCRITTO DAL CLIENT : %d \n" , m.type , m.length , stream_fd);
        }
    
    pthread_mutex_lock(&mutex_file_log);

    SYSC(retvalue , write(log_fd, buffer_log, strlen(buffer_log)) , "nella write del file log");
    
    pthread_mutex_unlock(&mutex_file_log);
    //printf("caratteri scriti : %d", retvalue);
    
    return;
}

//FUNZIONE PER CONTROLLARE INPUT 
int check_word(char * string){
    bool check;
    for(int i = 0 ; i < strlen(string) ; i++){
    check = false; 
        for(int k = 97 ; k <= 122 ; k++){
            if(string[i] == k) check = true; 
        }
        for(int k = 48 ; k <= 57 ; k++){
            if(string[i] == k) check = true;  
        }
        if(!check) return 0;
    }
    return 1;
}

bool check_qu(char* string){
    
    for(int i = 0 ; i < strlen(string) ; i++){
        if(string[i]== 'q' && string[i+1] != 'u'){
            printf("Errore il carattere q da solo non è ammesso\n");
            return false;
        }
    }
    return true;
}

//FUNZIONI CREARE E VISUALIZZARE MATRICE
void visualizza_matrice(){    
 pthread_mutex_lock(&mutex_matrix);
 for(int i = 0 ; i < n ;  i++){
            for(int j = 0 ; j < n /*lPtr[i]*/ ; j++){
                if(matrix[i][j]== 'q'){
                  /*printf("|%c%c" , matrix[i][j] , matrix[i][j+1]);
                  j++;*/
                  printf("|qu") ;
                } 
                else printf("|%c " , matrix[i][j]);
            }
        printf("|\n");
    }
    pthread_mutex_unlock(&mutex_matrix);    
}



void crea_matrice(){
    
    //lettura file per matrice
    

    //creazione matrice 
    matrix = (char**)malloc(n * sizeof(char*));
    check_malloc(matrix);

    for(int i = 0 ; i < n ; i++){
        matrix[i] = (char*)malloc(n*sizeof(char));
        check_malloc(matrix[i]);
    }

    
    //controllo sul numero dei parametri: nome e file per creazione matrix 
    if(file_matrix_buffer != NULL && iteratore_file < (strlen(file_matrix_buffer)-1)){
        printf("Lettura caratteri matrice da file... \n");
        
        //printf("MATRIX : grndezza in byte file : %ld \n" , strlen(file_matrix_buffer) );    
        pthread_mutex_lock(&mutex_matrix);
            for(int i = 0 ; i < n ; i++){
                    
                for(int j = 0 ; j < n; j++){
                        
                        
                        genera_cella_file(i , j ,file_matrix_buffer[iteratore_file]);

                            if(file_matrix_buffer[iteratore_file] == 'Q'){
                                iteratore_file += 3;
                            }else iteratore_file += 2;
                        //printf("MATRIX : byte letti : %d \n" , iteratore_file );                    
                }
            }
        pthread_mutex_unlock(&mutex_matrix);

    }else{

            printf("Generazione matrice casuale... \n");

            pthread_mutex_lock(&mutex_matrix);

            for(int i = 0 ; i < n ; i++){
                for(int j = 0 ; j < n /*lPtr[i]*/ ; j++){
                    
                    genera_cella_random(i , j /*, lPtr[i]*/);
                    
                }
            }

            pthread_mutex_unlock(&mutex_matrix);
    }
    
}

//FUNZIONI PER MESSAGGI
void genera_messaggio(int stream_fd , char type , unsigned int length , char* data){
    
    Messaggio m;
    int retvalue; 
    m.type = type;
    m.length = length;
    m.data = data;
    
    SYSC(retvalue, write(stream_fd, &(m.type) , sizeof(char)), "nella write del type");
    SYSC(retvalue, write(stream_fd, &(m.length) , sizeof(unsigned int)), "nella write della lunghezza");
    if(m.length != 0){
        SYSC(retvalue, write(stream_fd , m.data , sizeof(char) * m.length),"nella write del data");
    }
                        
}

Messaggio ricevi_messaggio(int stream_fd){
    
    Messaggio m;
    ssize_t n_read;
    n_read = read(stream_fd, &(m.type), sizeof(char));

    if (n_read == 0) {
        printf("Connessione chiusa dal client\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;  
    }
    
    if (n_read == -1 && errno == EINTR) {
    
        printf("Operazione di read interrotta sul type!\n");
        if(disconessione){ //creo messaggio di chiusura
            disconessione = 0;
            m.type= MSG_ERR;
            m.length = 1;
            m.data = "G";
            return m;   
        }else{ //creo messaggio per inviare punteggio finale
            m.type= MSG_PUNTI_FINALI;
            m.length = 0;
            m.data = NULL;
            return m;   
        }
        
    }

    if (errno == ECONNRESET) { //socket chiuso improvvisamente
        printf("Connessione chiusa dal client in modo imprevisto!\n");

        printf("Operazione di read interrotta sul type causa chiusura client!\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;        
    }

    if (errno == EPIPE) { //socket chiuso
        printf("Il socket è stato chiuso.\n");

        printf("Operazione di read interrotta sul type causa chiusura client!\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;   
    }
    

    SYSC(n_read, read(stream_fd,&(m.length) ,  sizeof(unsigned int)), "nella read della length");

    if (n_read == -1 && errno == EINTR) {
    
        printf("Operazione di read interrotta sulla length !\n");
        if(disconessione){ //creo messaggio di chiusura
                disconessione = 0;
                m.type= MSG_ERR;
                m.length = 1;
                m.data = "G";
                return m;   
        }else{ //creo messaggio per inviare punteggio finale
            m.type= MSG_PUNTI_FINALI;
            m.length = 0;
            m.data = NULL;
            return m;   
        }
        
    }
    if (n_read == 0) { //socket chiuso
        printf("Il client è stato chiuso.\n");

        printf("Operazione di read interrotta sul type causa chiusura client!\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;   
    }
    
    if (errno == ECONNRESET) { //socket chiuso improvvisamente
        printf("Connessione chiusa dal client in modo imprevisto!\n");

        printf("Operazione di read interrotta sul type causa chiusura client!\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;   
    }

    if (errno == EPIPE) { //socket chiuso improvvisamente
        printf("Il socket è stato chiuso.\n");

        printf("Operazione di read interrotta sul type causa chiusura client!\n");
        m.type= MSG_ERR;
        m.length = 1;
        m.data = "I";
        return m;   
    }


    if(m.length != 0){
        m.data = (char*)malloc(sizeof(char)*m.length);
        check_malloc(m.data);
        SYSC(n_read, read(stream_fd, m.data, sizeof(char) * m.length), "nella read del data");
        
        if (n_read == -1 && errno == EINTR) {
    
            printf("Operazione di read interrotta nel data!\n");
            if(disconessione){ //creo messaggio di chiusura
                disconessione = 0;
                m.type= MSG_ERR;
                m.length = 1;
                m.data = "G";
                return m;   
            }else{ //creo messaggio per inviare punteggio finale
                m.type= MSG_PUNTI_FINALI;
                m.length = 0;
                m.data = NULL;
                return m;   
            }
        }

        if (n_read == 0) { //socket chiuso
            printf("Il client è stato chiuso.\n");

            printf("Operazione di read interrotta sul type causa chiusura client!\n");
            m.type= MSG_ERR;
            m.length = 1;
            m.data = "I";
            return m;   
        }

        if (errno == ECONNRESET) { //socket chiuso improvvisamente
            printf("Connessione chiusa dal client in modo imprevisto!\n");

            printf("Operazione di read interrotta sul type causa chiusura client!\n");
            m.type= MSG_ERR;
            m.length = 1;
            m.data = "I";
            return m;   
        }

        if (errno == EPIPE) { //socket chiuso
            printf("Il socket è stato chiuso.\n");

            printf("Operazione di read interrotta sul type causa chiusura client!\n");
            m.type= MSG_ERR;
            m.length = 1;
            m.data = "I";
            return m;   
        }
    
    }
    
    return m;
}


void invia_matrice_plus(int stream_fd){
    
    char* buffer = (char*)malloc(SMALL_BUF_SIZE); //buffer per inviare tempo
    time_t ora; //per vedere il tempo attuale

    if(!pausa){//se il gioco non è in pausa invio matrice e tempo
        //creo il messaggio della matrice, dividendola e inserendola in simple_matrix
        char* simple_matrix = (char*)malloc((n*n)+1);
        check_malloc(simple_matrix);

        pthread_mutex_lock(&mutex_matrix);
        strcat(simple_matrix,matrix[0]);
        strcat(simple_matrix,matrix[1]);
        strcat(simple_matrix,matrix[2]);
        strcat(simple_matrix,matrix[3]);
        pthread_mutex_unlock(&mutex_matrix);
        
        genera_messaggio(stream_fd , MSG_MATRICE , (n*n) , simple_matrix);
        printf("THREAD : Matrice inviata al client : %d \n" , stream_fd);
        // calcolo tempo rimanente
        
        time(&ora);
        int tempo_rimanente = durata_partita - (int)difftime(ora,tempo_inizio);
        printf("tempo rimanenente : %d\n" , tempo_rimanente);
        sprintf(buffer,"%d",tempo_rimanente);//trasforma int in stringa mi sa che causa stack smashin da fare domani
        //memmove(buffer,&tempo_rimanente,sizeof(int)); //per provare qualcosa di diverso sposta dati in memoria
        //printf("buffer : %s\n" , buffer);
        genera_messaggio(stream_fd,MSG_TEMPO_PARTITA,4,buffer);
        printf("THREAD : Tempo partita inviato al client : %d \n" , stream_fd);
    
    }else{ //gioco in pausa invio solo tempo rimanente fine pausa

        time(&ora);
        //printf("ora : %ld\n" , ora);
        int tempo_rimanente = DURATA_PAUSA - (int)difftime(ora,tempo_inizio); //indica quanti secondi mancano alla fine della pausa
        printf("tempo rimanenente : %d\n" , tempo_rimanente);
        sprintf(buffer,"%d",tempo_rimanente);//trasforma int in stringa mi sa che causa stack smashin da fare domani
        //memmove(buffer,&tempo_rimanente,40);
        //printf("buffer : %s\n" , buffer);
        genera_messaggio(stream_fd , MSG_TEMPO_ATTESA , 4 , buffer);
        printf("THREAD : Tempo fine pausa inviato al client : %d \n" , stream_fd);
    }
   

    
}


void check_malloc(void* ptr){
     if (ptr == NULL) {
        perror("Errore di allocazione memoria");
        exit(EXIT_FAILURE);
    }
}

bool string_in_array(char** arr, char* str , int length) {
    for (int i = 0; i < length; i++) {
        printf("confronto %s con %s \n" , arr[i], str);
        if (strcmp(arr[i], str) == 0) {
            return true;  
        }
    }
    return false;  
}


bool valide(int i , int j , bool visitati[n][n] , char* parola , int k){
    return( i >= 0 && i < n && j >= 0 && j < n && visitati[i][j] == false && parola[k] == matrix[i][j]);
}

void dfs(int i , int j , bool visitati[n][n] , char* parola , int k , bool* trovata , int direzioni[8][2]){ //funzione ricorsiva controlla celle intorno

    printf("visita: %c at (%d, %d), controllo: %c in posizione %d , lunghezza parola %zu: \n", matrix[i][j], i, j, parola[k], k , strlen(parola));
    visitati[i][j] = true;

    if((k+1) == strlen(parola)){ //k+1 perchè gia la prima lettera viene contata
        *trovata = true;
        printf("parola trovata = %d\n" , *trovata);
        return;
    }
    
    for(int d = 0 ; d < 8 ; d++){
        if(parola[k]=='q' && valide( i + direzioni[d][0] , j + direzioni[d][1] , visitati , parola , k+2)){ //devo saltare la validazione della u se trovo la q aggiungendo k+2 if(parola[k] == 'q)
            dfs( i + direzioni[d][0], j + direzioni[d][1] , visitati , parola , k+2 , trovata , direzioni);
        }
        if(valide( i + direzioni[d][0] , j + direzioni[d][1] , visitati , parola , k+1)){
            dfs( i + direzioni[d][0], j + direzioni[d][1] , visitati , parola , k+1 , trovata , direzioni);
        }
    }

    visitati[i][j] = false; //in modo tale da vedere altri cammini giusti se quello trovato è errato

}

void* scorrer_function(){
    //inizializzazione segnali

    //per usare sigwait devo usare sigset : implementazione consigliata in abiente multithread slide 66    
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGUSR1);  // Aggiung il segnale SIGUSR1
    pthread_sigmask(SIG_BLOCK, &set, NULL);  // Blocca SIGUSR1 nel thread


    int sig;

    char* str;
    while (1) {
        printf("SCORRER : IN ATTESA DI SEGNALE DI PAUSA: \n");
        sigwait(&set, &sig);  // Attendi SIGUSR1
        if (sig == SIGUSR1) {
            printf("SCORRER : SEGNALE DI SIGUSR1 ARRIVATO CORRETTAMENTE: \n");
             
             //creo char per classifica
            msg_finale[0] = '\0';
            printf("SCORRER : Giocatore - Punteggio\n");
            visita_lista(coda_p);

            Coda_punteggi* current = coda_p;
           
            pthread_mutex_lock(&coda_mutex_p);

    
            while(current != NULL){
                    str = pop_p(current);
                    current = current -> next; //vado avanti
                    printf("SCORRER : %s" , str);
                    strcat(msg_finale , str);
            }

            if(current == NULL) printf("coda vuota\n");
            coda_p = NULL;

            pthread_mutex_unlock(&coda_mutex_p);
           
            
        }

    }
    
    
}


//funzione per thread che crea matrice e gestisce tempo e pausa
void* gestore_matrici_function(){ //potevo usare anche alarm che invia in automatico un segnale di allarme dopo x tempo

   
    crea_matrice(); //è globale
    visualizza_matrice(matrix);
    time(&tempo_inizio);

    while(true){
        
        sleep(durata_partita);


        printf("TEMPO : partita_finita, inizio pausa\n");

        pausa = 1;

        pthread_mutex_lock(&mutex_bacheca);
        //inizializzo bacheca vuota
        bacheca[0] = '\0';
        numero_messaggi = 0;
        pthread_mutex_unlock(&mutex_bacheca);
        
        time(&tempo_inizio);
        
        // Invia un segnale ai thread per iniziare la pausa
        
        printf("TEMPO : nomi registrati : %d \n" , nomi_registrati);
        printf("TEMPO : client attivi : %d \n" , client_attivi);
        
        //invio segnale solo a client registrati, blocca le read e setta errno
        pthread_mutex_lock(&mutex_client_r);
        for (int i = 0; i < MAX_NUM_CLIENTS ; i++) {

            printf("GESTORE : POSTO N %d NELLO STATO : %d \n" , i , client_r[i]);
            if(client_r[i] == 1 ){
               printf("TEMPO : invio segnale al thread n %d con tid %ld \n" , i , (long)gestore[i]);
                if (pthread_kill(gestore[i], SIGUSR1) != 0) {
                    perror("Errore nell'invio del segnale");
                }
                printf("TEMPO : segnale inviato \n");  
            }
           
        }
        pthread_mutex_unlock(&mutex_client_r);
        
        
       
        sleep(3); //il tempo che i thread mettono i messaggi nella coda
        printf("TEMPO : invio segnale allo scorrer con tid : %ld \n" , scorrer  );
        pthread_kill(scorrer ,SIGUSR1);
        
        sleep(DURATA_PAUSA-3); //dorme per il tempo della pausa

        printf("TEMPO : fine pausa , inizio partita\n");
        crea_matrice(); //è globale
        visualizza_matrice(matrix);
        pausa = 0;

        pthread_mutex_lock(&mutex_bacheca);
        bacheca[0] = '\0';
        numero_messaggi = 0;
        pthread_mutex_unlock(&mutex_bacheca);

        time(&tempo_inizio);                           
        
    }
    return 0;
}

// Funzione per gestire il segnale SIGUSR1
void sigusr1_handler(int sig) {
    //interrupt_flag = 1;  // Impostiamo il flag di interruzione
    printf("segnale ok \n");
}

//segnale per sigint
void sigint_handler(int sig){

    int retvalue;
    printf("\n");
    printf("TERMINATOR : Chiusura server \n");
        
    //invio segnale a tutti i client attivi
    pthread_mutex_lock(&mutex_client_a);
        for (int i = 0; i < MAX_NUM_CLIENTS ; i++) {

            if(client_a[i] == 1 ){
               genera_messaggio(client_fd[i] , MSG_SERVER_SHUTDONW , 0 , NULL);
            }
           
        }
        pthread_mutex_unlock(&mutex_client_a);

    sleep(1);

    printf("mandato messaggio di chiusura ai client \n");

    SYSC(retvalue, close(server_fd), "nella close del server_fd"); //chiusura server_fd
    SYSC(retvalue, close(log_fd) , "nella close del file di log"); //chiusura file di log
    //chiusura connessioni FATTO DIRETTAMENTE DAI CLIENT
    /*for(int i = 0 ; i < client_attivi ; i++){
        SYSC(retvalue , close(client_fd[i]) ,"Nella close dei client_fd");
    }*/
    
    sleep(2);

    //libero risorse allocate dinamicamente

     //libera memoria allocata per matrix
    for(int i = 0 ; i < n ; i++){
            free(matrix[i]);
    }
    free(matrix);
    free(client_r);  //mappa client registrati
    free(client_a);  //mappa client attivi
    free(ultimo_messaggio); //memoria per i tempi
    free(bacheca);  // Libera spazio per la bacheca
    freeTrie(root);//funzione che libera memoria allocata dal dizionario
    if (file_matrix_buffer != NULL) {
        free(file_matrix_buffer); // Libera il buffer della matrice
    }
    free_coda_punteggi(coda_p);
    free_coda_utenti(coda_utenti);
    exit(EXIT_SUCCESS);
}

//funzione per gestire l'alarm della disconessione
void timer_handler(int sig) {
    if(sig == SIGUSR2){
        printf("Segnale di disconnessione ricevuto (SIGUSR2)\n");
        disconessione = 1;
    }
    
}


//funzione per thread che tiene conto di tutti i tempi di disconnessione
void* timer_function(void *arg) {
    while (1) {
        sleep(3); //controllo ogni secondo

        //controllo i timer di ogni thread con client attivo
        for (int i = 0; i < MAX_NUM_CLIENTS; i++) {
            
            if(client_a[i] == 1){


                time_t ora;
                time(&ora);

                //printf("TIMER : POSTO %d CON VALORE %d TEMPO ULTIMO MESSAGGIO : %d , ORA : %d \n" , i , client_a[i] , (int)ultimo_messaggio[i] , (int)ora  );

                //controllo se il client ha superato il tempo max
                if (difftime(ora, ultimo_messaggio[i]) > tempo_disconnessione) {
                    //invio segnale al thread che supera tempo
                    printf("TIMER: invio segnale di disconnessione al thread %d\n", i);
                    pthread_kill(gestore[i], SIGUSR2);  //invio il segnale SIGUSR2
                }
            }  
        }
    }

    return NULL;
}



/// funzione per thread client

void *server_function(void*arg){

    int retvalue;
    char** parole = (char**)malloc(sizeof(char*));
    check_malloc(parole);

    ArgomentiT* args = (ArgomentiT*)arg;


    int p = 0 ; //iteratore per parole
    int punti_totali = 0;
    char* nome_utente = NULL;

    //signal(SIGUSR2, timer_handler); //gestore per segnale di disconnessione non funziona bene
    
    //maschero il segnale sigusr2 per gestirlo con il timer handler
    struct sigaction sa_timer;
    sa_timer.sa_handler = timer_handler;
    sa_timer.sa_flags = 0;
    sigemptyset(&sa_timer.sa_mask);
    sigaction(SIGUSR2, &sa_timer, NULL);

    //maschero il segnale sigusr1 per gestirlo con l'handler
    struct sigaction sa;
    sa.sa_handler = sigusr1_handler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGUSR1, &sa, NULL);

    
    time(&ultimo_messaggio[args->indice]); //inizio timer ultimo messaggio inviato
    //alarm(tempo_disconnessione); //inizio timer disconnessione
    do
    {   
        printf("THREAD : in attesa di un messaggio\n");
        Messaggio m = ricevi_messaggio(args->client_fd);
        
        genera_log(m , args->client_fd);
        //alarm(tempo_disconnessione); //aggiorno timer disconnessione
        
        if(m.type != MSG_PUNTI_FINALI){ //senno ogni volta che arriva il messaggio della classfica si aggiorna
            time(&ultimo_messaggio[args->indice]); //aggiorno timer
        }

        

        printf("THREAD : messaggio ricevuto dal client: %d \n" , args->client_fd);
        if(m.length != 0){
            printf("MESSAGGIO : Tipo : %c , Lunghezza : %d , Data : %s \n" , m.type , m.length , m.data);
        }else{
            printf("MESSAGGIO : Tipo : %c , Lunghezza : %d \n" , m.type , m.length);
        }
        
        
        switch(m.type){ 
            
            case MSG_PUNTI_FINALI: //FINALMENTE LA READ SI BLOCCA E IL TREAD CONTINIUA
                    
                if(nome_utente!= NULL){ //che è la stessa cosa di dire se l'utente è registrato
                    //salvataggio dati nella coda
                    //printf("THREAD : punti totali : %d\n" , punti_totali);
                    push_p(nome_utente,punti_totali);
                    sleep(5); //aspetto scorrer finisce
                    genera_messaggio(args -> client_fd , MSG_PUNTI_FINALI , BUF_SIZE, msg_finale); //invio punteggio totale
                    printf("THREAD : PUNTI TOTALI INVIATI AL CLIENT : %d \n" , args->client_fd);
                }
                break;

            case MSG_POST_BACHECA: 
                    
                    pthread_mutex_lock(&mutex_bacheca);
                    numero_messaggi++;
                    printf("numero_messaggi : %d\n" , numero_messaggi );
                    if(numero_messaggi > 8){
                        printf("Errore troppi messaggi nella bacheca");
                        genera_messaggio(args-> client_fd , MSG_ERR , 1 , "B" );
                        numero_messaggi--;
                        pthread_mutex_unlock(&mutex_bacheca);
                        break;
                    
                    }
                    strcat(bacheca , "UTENTE : ");
                    strcat(bacheca , nome_utente);
                    strcat(bacheca , " -> ");
                    strcat(bacheca , m.data );
                    strcat(bacheca , "\n");
                    pthread_mutex_unlock(&mutex_bacheca);

                    printf("bacheca aggiornata con la scritta : %s scritta da : %s \n" , m.data , nome_utente);
                    genera_messaggio(args-> client_fd , MSG_OK , 1 , "B");
                break;
            
            case MSG_SHOW_BACHECA:

                    pthread_mutex_lock(&mutex_bacheca);
                    genera_messaggio(args -> client_fd , MSG_SHOW_BACHECA , strlen(bacheca) , bacheca );
                    pthread_mutex_unlock(&mutex_bacheca);
                    printf("invio bacheca \n");
                    break;
            
            case MSG_LOGIN_UTENTE:


                    if(string_in_coda_u_login(m.data)){
                        pthread_mutex_lock(&mutex_client_r);

                        printf("THREAD : login di %s successo \n" , m.data);
                    
                        client_r[args->indice] = 1; //client registrato
                        nome_utente = (char*)malloc(MAX_PROMPT2_LENGHT+1);
                        strcpy(nome_utente , m.data);
                        genera_messaggio(args->client_fd , MSG_OK , 1 , "L"); //utente presente riaccede con quel nome
                        pthread_mutex_unlock(&mutex_client_r);

                    }else{
                        printf("THREAD : login di %s insuccesso \n" , m.data);
                        genera_messaggio(args->client_fd , MSG_ERR , 1 , "L");
                    }
                    break;

            case MSG_CANCELLA_UTENTE:
                    if(string_in_coda_u(nome_utente)){

                        pthread_mutex_lock(&mutex_client_r);
                        nomi_registrati--; //numero di nomi registrati aggiornato
                        client_r[args->indice] = 0; //lo levo dai client registrati
                        pthread_mutex_unlock(&mutex_client_r);
                        
                        pop_u(nome_utente);
                        printf("THREAD : Utente %s cancellato correttamente \n" , nome_utente);
                        nome_utente = NULL; //in modo tale che non è più registrato
                        genera_messaggio(args->client_fd , MSG_OK , 1 , "C");

                    }else{
                        printf("THREAD : Utente non registrato \n");
                        genera_messaggio(args->client_fd , MSG_ERR , 1 , "C");
                    }
                    break;

            case MSG_ERR :

                    //diminuisco client attivi, chiudo la connessione e diminiusco il numero di utenti attivi
                    if(m.data[0] == 'I' || m.data[0] == 'G'){

                        if(m.data[0] == 'G'){ //se è un messaggio di disconessione devo chiudere il client e poi fare le operazioni

                            genera_messaggio(args -> client_fd , MSG_SERVER_SHUTDONW , 0 , NULL);
                        }

                        if(nome_utente != NULL){ //caso utente registrato
                            pthread_mutex_lock(&mutex_client_a);
                            pthread_mutex_lock(&mutex_client_r);
                            //diminiuzione client attivi
                            client_attivi--;

                            //diminiuzione utenti giocanti
                            client_a[args->indice] = 0; //non più attivo
                            client_r[args->indice] = 0; //non più registrato
                            string_in_coda_u_notlogin(nome_utente); //adesso il nome può essere usato

                            pthread_mutex_unlock(&mutex_client_r);
                            pthread_mutex_unlock(&mutex_client_a);

                            SYSC(retvalue , close(args->client_fd), "nella close del client_fd causa chiusura imprevista");
                            printf("SERVER : thread n %d ha terminato il suo lavoro " , args->indice);
                            pthread_exit(NULL);
                        }else{ //caso utente non registrato

                            pthread_mutex_lock(&mutex_client_a);
    
                            //diminiuzione client attivi
                            client_attivi--;

                            //diminiuzione utenti giocanti
                            client_a[args->indice] = 0; //non più attivo

                            pthread_mutex_unlock(&mutex_client_a);

                            SYSC(retvalue , close(args->client_fd), "nella close del client_fd causa chiusura imprevista");
                            printf("SERVER : thread n %d ha terminato il suo lavoro " , args->indice);
                            pthread_exit(NULL);
                        }

                    }

                    
                    
                    
                    break;
            
            case 'R':  
     
                    if(nomi_registrati == MAX_NUM_CLIENTS - 1){
                        printf("THREAD : Server pieno...");
                        genera_messaggio(args->client_fd , MSG_ERR , 1 , "S");
                        break;
                    }

                  
                        if(string_in_coda_u(m.data)){ 
                                printf("THREAD : Errore utente già registrato\n");
                                
                                genera_messaggio(args->client_fd , MSG_ERR , 1 , "U"); //errore di tipo utente già registrato
                                break;
                        }
                    

                    //race conditions 
                    
                    push_u(m.data);
                    genera_messaggio(args->client_fd , MSG_OK , 1 , "R");
                    printf("THREAD : utente registrato con successo \n");

                    pthread_mutex_lock(&mutex_client_r);
                    nomi_registrati++; //numero di utenti registrati aumentato
                    client_r[args -> indice] = 1;

                    pthread_mutex_unlock(&mutex_client_r);
                    nome_utente = (char*)malloc(MAX_PROMPT2_LENGHT+1);
                    strcpy(nome_utente , m.data);
                    printf("THREAD : numero utenti attivi aggiornato: %d \n", nomi_registrati);
                    //................///


                    //invio matrice + invio tempo restante///

                    invia_matrice_plus(args->client_fd);


                    //................//
                    break;
                    
            
            case 'M': 
                        invia_matrice_plus(args->client_fd);
                        break;
            
            case 'W':

                         if(pausa){
                            printf("THREAD : il gioco è in pausa impossibile proporre parole\n");
                            char buffer[sizeof(int)]; //buffer per inviare tempo
                            time_t ora; //per vedere il tempo attuale
                            time(&ora);
                            int tempo_rimanente = DURATA_PAUSA - (int)difftime(ora,tempo_inizio); //indica quanti secondi mancano alla fine della pausa
                            memmove(buffer,&tempo_rimanente,sizeof(int));
                            //sprintf(buffer,"%d",tempo_rimanente);//trasforma int in stringa mi sa che causa stack smashin da fare domani
                            genera_messaggio(args->client_fd , MSG_TEMPO_ATTESA , sizeof(int) , buffer);
                            break;
                        }
                        
                        if(search(args->root,m.data)){
                            printf("THREAD : parola: %s, presente nel dizionario\n" , m.data);
                            
                        }else{
                            printf("THREAD : parola: %s, non presente nel dizionario\n" , m.data);
                            genera_messaggio(args->client_fd , MSG_ERR , 1 , "D" );
                            break;
                        }
                        
                        if(p==0){
                            printf("THREAD : prima parola aggiunta\n");
                            parole[p] = (char*)malloc(sizeof(char) * m.length);
                            parole[p] = m.data;
                            check_malloc(parole[p]);
                            p++;

                            printf("THREAD : numero parole salvate: %d \n " , p);                            
                        }else{
                                
                            if(string_in_array(parole,m.data, p)){
                                printf("THREAD : Errore parola: %s già proposta \n", m.data);
                                genera_messaggio(args->client_fd, MSG_PUNTI_PAROLA, 1, "0" ); 
                                break;
                            }

                            parole = (char**)realloc(parole, sizeof(char*) * (p+1)); // aggiorno la grandezza dell'array di parole per la prossima stringa (p+1) perchè p parte da 1
                            check_malloc(parole);

                            parole[p] = (char*)malloc(sizeof(char) * m.length); //aggiungo la parola
                            parole[p] = m.data;
                            check_malloc(parole[p]);
                            p++; //numero parole aggiornato
                            printf("THREAD : numero parole salvate: %d \n " , p);
                        }
                        //.................................................//

                        int direzioni[8][2] = { //lo alloco ogni volta errore

                            {-1 , -1}, //sopra a sinistra
                            {-1 , 0 }, //sopra a centro
                            {-1 , +1}, //sopra a sinistra
                            { 0 , -1}, //a sinistra
                            { 0 , +1}, //a destra
                            { +1, -1}, //sotto a sinistra
                            { +1 , 0}, //sotto a centro
                            { +1 ,+1}  //sotto a destra
                        };


                        bool visitati[n][n] =  {false};
                        bool* trovata = (bool*)malloc(sizeof(bool));
                        check_malloc(trovata);
                        *trovata = false;

                        int l = 0; //iteratore m.data
                        for(int i = 0 ; i < n; i++){
                            for(int j = 0 ; j < n ; j++){
                                
                                if(m.data[l] == matrix[i][j]){
                        
                                    dfs(i , j , visitati , m.data , l , trovata,direzioni);                   
                                    
                                }
                            }
                        }
                        //controllo se la dfs ha trovato la parola
                        if(*trovata){
                            printf("THREAD : Parola trovata\n");
                            char* buffer = (char*)malloc(strlen(m.data)+1);// + 1 di \n , zu per long unsigned int
                            int caratteri_scritti = sprintf(buffer, "%zu" ,strlen(m.data)); //sprintf ci permette di trasformate la lunghezza di data in string e inserirla nel buffer; ritorna il numero di caratteri scritti 
                            punti_totali += strlen(m.data); //aggiorno il punteggio totale
                            genera_messaggio(args->client_fd , MSG_PUNTI_PAROLA , caratteri_scritti , buffer ); 

                        }else{
                            printf("THREAD : Parola non trovata\n");
                            genera_messaggio(args->client_fd , MSG_PUNTI_PAROLA , 1 , "0" );
                        }
                        break;


            default: 
                        printf("THREAD : Errore nel type del messaggio..\n");
                        break;
            
        }
    
    

    } while (1);//da cambiare

    return 0;
}





////////.....IMPLEMENTAZIONE FUNZIONI TRIE.........//////////


//funzione per creare un nuovo nodo
TrieNode* create_node() {
    TrieNode* newNode = (TrieNode*)malloc(sizeof(TrieNode));
    check_malloc(newNode);
    newNode->ultima_lettera = 0;  //il primo non rappresenta la fine di una parola
    for (int i = 0; i < GRANDEZZA_ALFABETO; i++) {
        newNode->children[i] = NULL;  // Inizializza tutti i figli a NULL
    }
    return newNode;
}

//funzione per inserire una parola nella Trie
void insert(TrieNode* root, char* word) {
    TrieNode* current = root;
    //printf(" Parola :%s inserita correttamente nella Trie.\n", word);
    while (*word) {
        int index = *word - 97;  //calcola l'indice per il carattere

        //se il nodo per quel carattere non esiste viene creato
        if (current->children[index] == NULL) {
            current->children[index] = create_node();
        }

        current = current->children[index];  //passiamo al nodo successivo
        word++;  //passiamo al prossimo carattere
    }

    //indica che siamo a fine parola
    current->ultima_lettera = 1;
}

//funzione per cercare una parola nella Trie
int search(TrieNode* root,  char* word) {
    TrieNode* current = root;
    while (*word) {
        int index = *word - 97;  //calcola l'indice per il carattere
        
        //se il nodo non esiste, la parola non è presente
        if (current->children[index] == NULL) {
            printf("La parola '%s' non è presente nella Trie.\n", word);
            return 0;
        }

        current = current->children[index];  //passiamo al nodo successivo
        word++;  //passiamo al prossimo carattere
    }

    return(current != NULL && current->ultima_lettera);
}

//funzione per deallocare la memoria della Trie
void freeTrie(TrieNode* root) {
    for (int i = 0; i < GRANDEZZA_ALFABETO; i++) {
        if (root->children[i] != NULL) {
            freeTrie(root->children[i]); 
        }
    }
    free(root);  //dealloca il nodo corrente
}


//////////////////////////funzioni per coda punteggi////////////////

//funzione aggiungi nodo alla lista mettendolo in ordine decrescente
void push_p(char* nome_utente , int punteggio){ 
    pthread_mutex_lock(&coda_mutex_p);
    
    Coda_punteggi* nuovo_nodo =(Coda_punteggi*)malloc(sizeof(Coda_punteggi)); 
    check_malloc(nuovo_nodo);
    nuovo_nodo->nome_utente = (char*)malloc(MAX_PROMPT2_LENGHT+1);
    check_malloc(nuovo_nodo->nome_utente);

    //printf("segmentation fault 1\n");
    strcpy(nuovo_nodo ->nome_utente , nome_utente);
    nuovo_nodo->punteggio = punteggio;
    nuovo_nodo->next = NULL; //per evitare errori

    printf("CODA : INSERISCO NODO: %s PUNTEGGIO: %d  \n" , nuovo_nodo->nome_utente , nuovo_nodo-> punteggio);
    
    if(coda_p == NULL){
        //Se la coda è vuota gli passo il puntatore al primo nodo 
        printf("CODA : PRIMO NODO INSERITO \n");
        coda_p = nuovo_nodo; 
        
    }else{
        //scorro la lista fino a trovare la posizione giusta
        Coda_punteggi* x = coda_p; 
        
        //se il nuovo nodo ha un punteggio più alto di quello della testa
        if (punteggio > x->punteggio) {
            nuovo_nodo->next = coda_p;  //il nuovo nodo diventa la testa della lista
            coda_p = nuovo_nodo;

        } else {
            //oppure scorro la lista fino a trovare la posizione giusta
            while (x->next != NULL && x->next->punteggio >= punteggio) {//fino a che il nodo prossimo esiste ed ha un punteggio maggiore del nodo attuale
                x = x->next;
            }

            //Inserisco il nuovo nodo dopo x
            nuovo_nodo->next = x->next;
            x->next = nuovo_nodo;
        }
        printf("CODA: NODO INSERITO NELLA POSIZIONE GIUSTA\n");
    }
    pthread_mutex_unlock(&coda_mutex_p);
}

char* pop_p(Coda_punteggi* x){ //estrae nodi
    
   
    //creo stringa da restituire
    char* risultato = (char*)malloc(MAX_PROMPT2_LENGHT + sizeof(int) + 10);
    check_malloc(risultato);
    
    //imposto stringa vuota
    risultato[0] = '\0';


    //gli concateno i valori del nodo
    strcat(risultato, x -> nome_utente );
    strcat(risultato, " -> " );
    sprintf(risultato + strlen(risultato), "%d", x -> punteggio); //prendo l'ultimo carattere
    strcat(risultato , "\n");
    
    //stampo il risultato
    printf("CODA : riga estratta : %s", risultato);
    
    return risultato;
    
}

void visita_lista(Coda_punteggi* head) { //da cancellare
    pthread_mutex_lock(&coda_mutex_p);
    Coda_punteggi* x = head;
    
    //itera sulla lista finché non arriva alla fine (next == NULL)
    while (x != NULL) {
        //stampa i valori di nome_utente e punteggio
        printf("FAKE : Nome utente: %s, Punteggio: %d\n", x->nome_utente, x->punteggio);
        
        //passa al nodo successivo
        x = x->next;
    }
    pthread_mutex_unlock(&coda_mutex_p);
}

///////////////////funzioni per coda utenti//////////////////////////////////////


void push_u(char* name){
    pthread_mutex_lock(&coda_mutex_u);

    //creo il nodo da inserire
    Coda_utenti* new_node = (Coda_utenti*)malloc(sizeof(Coda_utenti));
    check_malloc(new_node);

    new_node -> nome_utente = (char*)malloc(MAX_PROMPT2_LENGHT+1);
    new_node -> occupato = 1;
    check_malloc(new_node -> nome_utente);
    strcpy(new_node -> nome_utente , name); //così fa la copia e non si perde
    //coda_utenti -> nome_utente = name; così non  va bene perchè quando cambia il puntatore poi il dato si perse 
    new_node -> next = NULL; //per evitare problemi

    //se la coda è vuota inserisco il primo nodo
    if(coda_utenti == NULL){
        coda_utenti = new_node; //ma così quando faccio la seconda iterazione il dato non  si perde?
        
        
        printf("Inserisco primo utente : %s \n" , name);
    }else{
        Coda_utenti* x = coda_utenti;
        while(x -> next != NULL){
            x =  x -> next;
        }//arrivo alla fine della coda
        printf("Inserisco l'ennesimo utente : %s \n" , name);
        x -> next = new_node;
    }

    pthread_mutex_unlock(&coda_mutex_u);
}


void pop_u(char* name) { //elimina utente
    pthread_mutex_lock(&coda_mutex_u);

    //se la coda è vuota non devo rimuovere niente
    if (coda_utenti == NULL) {
        pthread_mutex_unlock(&coda_mutex_u);
        return;  
    }

    Coda_utenti* attuale = NULL; //primo nodo 
    Coda_utenti* avanti = coda_utenti; //prendo la coda e la inizio a scorrere

    //cerca il nodo corrispondente
    while (avanti != NULL) {
        if (strcmp(avanti->nome_utente, name) == 0) { //nodo trovato
            
            if (attuale == NULL) {
                
                coda_utenti = avanti->next; //se il nodo da rimuovere è il primo nodo, basta che sposto il puntatore di coda_utente avanti
            } else {

                attuale->next = avanti->next; //scalo di un nodo
            }

            //libero memoria
             
            free(avanti->nome_utente);  
            free(avanti);  

            pthread_mutex_unlock(&coda_mutex_u);
            return;  
        }
        attuale = avanti;
        avanti = avanti->next;
    }

    pthread_mutex_unlock(&coda_mutex_u);
}


int string_in_coda_u(char* str) {

    pthread_mutex_lock(&coda_mutex_u); 

    Coda_utenti* current = coda_utenti;

    //controllo se il nome è presente
    while (current != NULL) {
        if (strcmp(current->nome_utente, str) == 0) {
            pthread_mutex_unlock(&coda_mutex_u);
            return 1;  //nome presente
        }
        current = current->next;
    }

    pthread_mutex_unlock(&coda_mutex_u);
    return 0;  //nome non presente
}

int string_in_coda_u_login(char* str) {

    pthread_mutex_lock(&coda_mutex_u); 

    Coda_utenti* current = coda_utenti;

    //controllo se il nome è presente
    while (current != NULL) {
        if (strcmp(current->nome_utente, str) == 0 && current -> occupato == 0) {
            
            current -> occupato = 1; //imposto nome in uso da controllare se funziona bene
            pthread_mutex_unlock(&coda_mutex_u);
            return 1;  //nome presente e libero
            
        }
        current = current->next;
    }

    pthread_mutex_unlock(&coda_mutex_u);
    return 0;  //nome non presente o occupato
}


void string_in_coda_u_notlogin(char* str) {

    pthread_mutex_lock(&coda_mutex_u); 

    Coda_utenti* current = coda_utenti;

    //controllo se il nome è presente
    while (current != NULL) {
        if (strcmp(current->nome_utente, str) == 0) {
            
            current -> occupato = 0; //imposto nome non più in uso
            pthread_mutex_unlock(&coda_mutex_u);
            return;  //nome presente e impostato libero
            
        }
        current = current->next;
    }

    pthread_mutex_unlock(&coda_mutex_u);
    return;  //nome non presente 
}



//funzioni di pulizia sono uguali ma meglio divise per possibili cambiamenti
void free_coda_punteggi(Coda_punteggi* head) {
    Coda_punteggi* x = head;
    Coda_punteggi* next_node;

    while (x != NULL) {
        next_node = x->next; //salvo il puntatore al prossimo nodo
        free(x->nome_utente); //free il nome utente
        free(x);       //free il nodo corrente
        x = next_node;  //passo al prossimo nodo
    }
}

void free_coda_utenti(Coda_utenti* head) {
    Coda_utenti* x = head;
    Coda_utenti* next_node;

    while (x != NULL) {
        next_node = x->next;  
        free(x->nome_utente); 
        free(x);              
        x = next_node;        
    }
}

