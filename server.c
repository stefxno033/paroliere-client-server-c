#include "macro.h"


void server(char* nome_server , int porta_server , TrieNode* root , int seed , char* file_matrice){
    //creaazione thread che riceve le chiamate
    
    int file_fd,retvalue; //File descriptor e valore di ritorno syscall (cioè caratteri letti)
    pthread_t gestore_matrici; //thread tempo e generazione matrice
    pthread_t timer_thread; //thread per gestione tempo disconnessione
    client_attivi = 0; //tiene conto dei client attivi = thread_attivi != nomi registrati
    nomi_registrati = 0; //tiene conto dei nomi registrati
    numero_messaggi = 0; //max numero messaaggi nella bacheca
    int index; //indice posizione client nelle mappe
    client_r = (int*)calloc(MAX_NUM_CLIENTS, sizeof(int)); //mappa client registrati
    client_a = (int*)calloc(MAX_NUM_CLIENTS, sizeof(int)); //mappa client attivi
    ultimo_messaggio = (time_t*)calloc(MAX_NUM_CLIENTS, sizeof(time_t)); //inizializzo tutti i tempi a 0


    //gestione segnale sigint per chiudere tutto
    struct sigaction sa_sigint;
    sa_sigint.sa_handler = sigint_handler;
    //sa_sigint.sa_flags = 0;
    sigemptyset(&sa_sigint.sa_mask);
    sigaction(SIGINT, &sa_sigint, NULL); //forse devo usare la syscall


    //spazio per bacheca
    bacheca = (char*)malloc((MAX_PROMPT_LENGHT + MAX_PROMPT1_LENGHT)*8 + 20 ); //aggiungo 20 per caratteri in più
    
    //creo buffer per matrice 
    if(file_matrice != NULL){
        file_matrix_buffer = (char*)malloc(BUF_SIZE);
        
        SYSC(file_fd , open(file_matrice , O_RDONLY), "errore open file sorgente" ); //file aperto in sola lettura con puntatore (offset) all'inizio
        //SYSC(retvalue , lseek(file_fd , matrici_lette))
        SYSC(retvalue , read(file_fd , file_matrix_buffer , BUF_SIZE), "nella read");
        printf("BYTE LETTI DAL FILE: %d \n" , retvalue);
        SYSC(retvalue , close(file_fd) , "nella close del file");
        printf("durata partita: %d\n" , durata_partita);
    }

    //apro file log per la scrittura
    printf("file di log creato - aperto \n ");
    SYSC(log_fd,(open("log.txt", (O_CREAT | O_APPEND | O_WRONLY) , MODE)) , "nella open/creazione file log");

    //per connessione con i client
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len;  

    //creo thread 
    SYSC(retvalue , pthread_create( &timer_thread , NULL , timer_function , NULL) , "nella creazione del thread per i timer");
    SYSC(retvalue , pthread_create( &gestore_matrici , NULL , gestore_matrici_function , NULL) , "nella creazione del thread per il tempo");
    SYSC(retvalue, pthread_create(&scorrer , NULL , scorrer_function , NULL) , "nella create dello scorrer");
    printf("creati thread timer , scorrer e gestore matrice \n");

    ////........///.............////...........////...........///////////

    // Creazione del socket
    SYSC(server_fd, socket(AF_INET, SOCK_STREAM, 0), "nella socket");

    // Inizializzazione della struttura server_addr
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(porta_server);
    server_addr.sin_addr.s_addr = inet_addr(nome_server);

    
    // Binding
    SYSC(retvalue, bind(server_fd, (struct sockaddr *) &server_addr, sizeof(server_addr)), "nella bind");

    // Listen
    SYSC(retvalue, listen(server_fd, 10), "nella listen");
    //printf("Server: in ascolto sulla porta %s...\n", porta_server);

        while(true){

            // Accept
            index = -1; //valore indice per controllare se server è pieno o dare posto
            printf("Server: in ascolto sulla porta %d...\n", porta_server);
            client_addr_len = sizeof(client_addr);

            pthread_mutex_lock(&mutex_client_a); //cerca un posto libero tra la mappa dei client attivi
            for(int i = 0 ; i < MAX_NUM_CLIENTS ; i++){
                printf("valore registrati %d \n" , client_a[i]);
                if(client_a[i] == 0){
                    index = i;
                    break;
                }
            }
            if(index == -1){
                printf("Sever pieno \n");
                continue;
            }
            
            pthread_mutex_unlock(&mutex_client_a);
            
            //devo sbloccare e ribloccare se no si blocca sulla accept
            SYSC(client_fd[index], accept(server_fd, (struct sockaddr *) &client_addr, &client_addr_len), "nella accept del server");
            printf("Server: connessione accettata.\n");

            pthread_mutex_lock(&mutex_client_a);
            client_a[index] = 1; //il client è attivo nella mappa
            client_attivi++;  //numero client aumentato
            pthread_mutex_unlock(&mutex_client_a);

            printf("Server : Creazione thread n %d : per la gestione della connessione \n" , index);
            
            ArgomentiT* args = (void*)malloc(sizeof(ArgomentiT));
            check_malloc(args);
            args -> client_fd = client_fd[index];
            args -> root = root;
            args -> indice = index;

            //creazione thread per gestione client
            SYSC(retvalue , pthread_create( &gestore[index] , NULL , server_function , args) , "nella creazione del thread");
            //registrazione utente
    
            printf("il thread n : %d con tid %ld sta operando \n" , index , (long)gestore[index] );
            

            
            
        }
        
        

    
}



