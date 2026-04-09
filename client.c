#include "macro.h"

int punti_totali;
bool registrato;
int stream_fd , retvalue;
int fine; //variabile per ciclo infinito



int client(char* nome_server , char* porta_server){

   
    struct sockaddr_in server_addr;
    
    // Creazione del socket
    SYSC(stream_fd, socket(AF_INET, SOCK_STREAM, 0), "nella socket");

    // Inizializzazione della struttura server_addr
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(porta_server));
    server_addr.sin_addr.s_addr = inet_addr(nome_server);


    
    printf("Connessione al server... con porta: %s \n" , porta_server);

    // Connect
    SYSC(retvalue, connect(stream_fd, (struct sockaddr *) &server_addr, sizeof(server_addr)), "nella connect");
    

    printf("Connesso al server...\n");
    return stream_fd;
}
  

void client_close(int stream_fd){
    int retvalue;
    // Chiusura del socket
    printf("chiusura client : %d \n" , stream_fd);
    SYSC(retvalue, close(stream_fd), "nella close");

}

void* controllore_function(/*void* arg*/){
    //ArgomentiC* argc = (ArgomentiC*)arg;
    int retvalue;

    while(1){ //controllo il tipo del messaggio ricevuto e faccio le azioni corrispondenti
        //printf("CONTROLLORE IN ATTESA\n");
        Messaggio m;
        m = ricevi_messaggio(stream_fd);

        /*
        if(m.length != 0){
            printf("MESSAGGIO RICEVUTO : Tipo : %c , Lunghezza : %d , Data : %s \n" , m.type , m.length , m.data);
        }else{
            printf("MESSAGGIO RICEVUTO : Tipo : %c , Lunghezza : %d \n" , m.type , m.length);
        }
        */

        
        if(m.type == MSG_PUNTI_FINALI){ 
                printf("\n");
                printf(BOLD GOLD"-------------CLASSIFICA-------------\n");
                printf("UTENTE PUNTEGGIO \n");
                printf("%s" , m.data);
                printf(BOLD BLUE"[PROMPT PAROLIERE]-->\n"RESET);
                printf(" ");
                
                
                continue;
        }

        if(m.type == MSG_TEMPO_ATTESA){
                printf("CONTROLLORE : la partita non è in corso \n");
                printf("CONTROLLORE : Tempo mancante: %d secondi\n" , atoi(m.data));
                continue;
        }

        if(m.type == MSG_SHOW_BACHECA){
            if(m.length == 0){
                printf("CONTROLLORE : La bacheca è vuota\n");
                continue;
            }
            printf(BOLD BIANCO"--------BACHECA--------\n");
            printf("%s" , m.data);
            printf("-----------------------\n"RESET);
            continue;
        }

        if(m.type == MSG_TEMPO_PARTITA){
            printf("CONTROLLORE : Tempo rimanente alla fine della partita: %d secondi \n" , atoi(m.data));
            continue;
        }

        if(m.type == MSG_MATRICE){
            printf("CONTROLLORE : Ecco la matrice:\n");
            printf(BOLD GOLD"---------MATRICE----------\n");
            //printf("Ecco la simple_matrix: %s \n" , m.data  );
            for(int i = 0 ; i < (n*n); i++){
                
                if(i%4 == 0 && i!=0)printf("|\n");
                    
                if(m.data[i]== 'q'){
                    printf("|qu") ;
                } 
                else printf("|%c " , m.data[i]);

            }
            printf("|\n");
            printf("-------------------------\n"RESET);
            continue;
        }

        if(m.type== MSG_ERR){

            printf(BOLD RED"---------ERRORE--------\n");
            if(m.data[0] == 'U'){
                printf("CONTROLLORE : Nome utente già in un uso \n");
            }
            if(m.data[0] == 'D'){
                printf("CONTROLLORE : Errore parola non presente nel dizionario \n");
            }
            if(m.data[0] == 'B'){
                printf("CONTROLLORE : messaggio non inviato alla bacheca (piena) \n");
            }
            if(m.data[0] == 'S'){
                printf("CONTROLLORE : troppi utenti registrati \n");
            }
            if(m.data[0] == 'C'){
                printf("CONTROLLORE : Impossibile cancellare un utente che non è stato registrato \n");
            }
            if(m.data[0] == 'L'){
                printf("CONTROLLORE : Login errato nome non presente o già in uso \n");
            }
            printf("---------------------------\n"RESET);
            continue;
        }

        if(m.type == MSG_SERVER_SHUTDONW){
            if(m.length == 0){
                printf(BOLD RED"\n-----------FINE------------\n"RESET);
                printf("CONTROLLORE : Il gioco è finito andate in pace \n");
                SYSC(retvalue, close(stream_fd), "nella close");
                kill(getpid() ,SIGUSR1); //termino il processo direttamente con sigint un pò brusco era meglio usare segnale per bloccare la read del main e fare la free del programma
            } 

        }

       

       if(m.type == MSG_PUNTI_PAROLA){
    
            printf(BOLD GREEN"CONTROLLORE : punti ottenuti : %s\n" , m.data);
            punti_totali += atoi(m.data);
            printf("CONTROLLORE : punti totali : %d\n"RESET , punti_totali);
            continue;
       }

       if(m.type == MSG_OK){ //problema con il messaggio di ok 
            //if(registrato == false){}
            if(m.data[0] == 'L'){
                printf(BOLD GREEN"CONTROLLORE : Login eseguito correttamente \n"RESET);
                registrato = true;
            }
            if(m.data[0] == 'R'){
                printf(BOLD GREEN"CONTROLLORE : Registrazione eseguita correttamente \n"RESET);
                registrato = true;
            }
            if(m.data[0] == 'B'){
                printf(BOLD GREEN"CONTROLLORE : Messaggio inserito in bacheca \n"RESET);
                
            }
            if(m.data[0] == 'C'){
                printf(BOLD GREEN"CONTROLLORE : Utente cancellato correttamente \n"RESET);
                registrato = false;
            }
            
            continue;
       }

   }
  return 0;
}

int main(int argc , char* argv[]) {
    char* prompt =  (char*)malloc((MAX_PROMPT_LENGHT)  * sizeof(char)); 
    punti_totali = 0;
    registrato = false;
    pthread_t controllore;
    int retvalue;
    fine = 0;


   
    check_malloc(prompt);
    //char* prompt_first = (char*)malloc(MAX_PROMPT1_LENGTH * sizeof(char));
    //char* prompt_second = (char*)malloc(MAX_PROMPT2_LENGTH * sizeof(char));
    //fatti in automatico dalla strtok

    if(argc != 3){
        printf("Numero di parametri errato");
        exit(EXIT_FAILURE);
    }

    stream_fd = client(argv[1] , argv[2]);

    //ArgomentiC* arg_c = (ArgomentiC*)malloc(sizeof(ArgomentiC));
    //arg_c -> stream_fd = stream_fd;
    SYSC(retvalue , pthread_create(&controllore , NULL , controllore_function , NULL /*arg_c*/) , "nella creazione del thread");
    
    
    //prompt paroliere con controllo argomenti
    while(fine == 0){
   
        sleep(1);
        printf(BOLD BLUE"[PROMPT PAROLIERE]--> "RESET);
        
        scanf(" %[^\n]" , prompt); //legge riga fino a \n cioè fine riga

        // Controllo dell'input
        if(strlen(prompt) >= MAX_PROMPT_LENGHT || strlen(prompt) == 0){
            printf("Errore lunghezza prompt... \n");
            continue;
        }

        char* prompt_first = strtok(prompt ," "); //strtok prende la stringa e la suddivide in "token" usando lo spazio " " come delimitatore
        char* prompt_second = strtok(NULL ," "); //NULL indica che la funzione deve tokenizzare la stessa stringa
        char* token;    //per scorrere il messaggio da inserire nella bacheca
        char* msg_bacheca = (char*)malloc(MAX_PROMPT_BACHECA); //messaggio da inserire nella bacheca
        
        
        
        printf("Prompt First: %s\n", prompt_first); 
        printf("Prompt Second: %s\n", prompt_second);
        
        
        //diversa -> != 0
        //uguale -> == 0
        if( strcasecmp(prompt_first,"aiuto") != 0 && 
            strcasecmp(prompt_first,"matrice") !=0 && 
            strcasecmp(prompt_first,"registra_utente") !=0 && 
            strcasecmp(prompt_first , "p") != 0 &&
            strcasecmp(prompt_first , "msg") != 0 &&
            strcasecmp(prompt_first , "show-msg") != 0 && 
            strcasecmp(prompt_first , "cancella_registrazione") != 0 && 
            strcasecmp(prompt_first , "login_utente") != 0 &&
            strcasecmp(prompt_first , "exit") != 0)
            {
            
            printf("Errore nel primo input...\n");
            continue;
        }

        if(prompt_second != NULL){ //se no mi darebbe segmentation fault perchè già l'input si è finito se il prompt_second  è NULL
            if(prompt_first[0] != 'm'){
                if(prompt_first[0] == 'p'){

                    if(strtok(NULL ," ") != NULL){ //se la parola dopo è diversa da NULL ci sono troppi argomenti
                        printf("Errore troppi argomenti passati al prompt...\n");
                        continue;
                    }

                    if(check_word(prompt_second) == 0){
                        printf("Errore caratteri errati...\n");
                        continue;
                    }

                }else if(prompt_first[1] != 's'){ //o così o mi darebbe segmentation fault nella p

                    if(strtok(NULL ," ") != NULL){ //se la parola dopo è diversa da NULL ci sono troppi argomenti
                        printf("Errore troppi argomenti passati al prompt...\n");
                        continue;
                    }

                    if(check_word(prompt_second) == 0){
                        printf("Errore caratteri errati...\n");
                        continue;
                    }

                }
                 
            }
            
        }

        
        switch(prompt_first[0]){
            case 'a':   //caso aiuto
                        if(prompt_second != NULL){
                            printf("Errore troppi argomenti passati al prompt...\n");
                            continue;
                        }
                        printf(" _______________________________________________________  \n");
                        printf("|.....................LISTA COMANDI.....................| \n");
                        printf("| 1.          registra_utente <nome_utente>             | \n");
                        printf("| 2.                     matrice                        | \n");
                        printf("| 3.               p <parola_proposta>                  | \n");
                        printf("| 4.             login_utente <nome_utente>             | \n");
                        printf("| 5.              cancella_registrazione                | \n");
                        printf("| 6.               msg <testo_messaggio>                | \n");
                        printf("| 7.                    show-msg                        | \n");
                        printf("| 8.                      exit                          | \n");
                        printf("|........................REGOLE.........................| \n");
                        printf("| 1.        massima lunghezza <nome_utente> == 10       | \n");
                        printf("| 2.       <parola_proposta> non può contener il        | \n");
                        printf("| 2.1     carattere 'q' senza il carattere 'u' dopo     | \n");
                        printf("| 3.      Non si può passare dalle celle già scelte     | \n");
                        printf("|_________________BUON DIVERTIMENTO_____________________| \n");
                        
                        break;

            case 'm': 
                    
                    if(prompt_first[1] == 'a'){ //caso matrice
                        if(!registrato){
                            printf("Utente non ancora registrato\n");
                            continue;
                        }

                        if(prompt_second != NULL){
                            printf("Errore troppi argomenti passati al prompt...\n");
                            continue;
                        }

                        genera_messaggio(stream_fd , MSG_MATRICE , 0 , NULL);
                        break;
                    }
                    if(prompt_first[1] == 's'){ //caso scrivo messaggio nella bacheca
                        if(!registrato){
                            printf("Utente non ancora registrato\n");
                            continue;
                        }

                        if(prompt_second == NULL){
                            printf("Errore non hai specificato il messaggio...\n");
                            continue;
                        }
                        
                        
                        strcat(msg_bacheca , prompt_second);
                        printf("messaggio bacheca : %s \n" , msg_bacheca);

                        while (strlen(msg_bacheca) <= MAX_PROMPT_BACHECA) {
                            if((token = strtok(NULL, " ")) != NULL){
                                printf("messaggio bacheca : %s \n" , msg_bacheca);
                                printf("aggiunta %s\n", token);
                                strcat(msg_bacheca , " ");
                                strcat(msg_bacheca , token);
                            }else{
                                break;
                            }
                        }

                        printf("messaggio bacheca : %s \n" , msg_bacheca);

                        genera_messaggio(stream_fd , MSG_POST_BACHECA ,strlen(msg_bacheca) , msg_bacheca );
                        break;
                    }
                        
                                                       
                        break;
            case 'r':    //caso registra utente
                        if(registrato){
                            printf("utente già registrato\n");
                            continue;
                        }

                        if(prompt_second == NULL){
                            printf("Errore non hai specificato il nome utente...\n");
                            continue;
                        }

                        if(strlen(prompt_second) > MAX_PROMPT2_LENGHT ){
                        printf("Errore secondoo input troppo lungo...\n");
                        continue;
                        }
                        
                        printf("avvio registrazione utente di %s\n" , prompt_second);
                        
                        //registrazione effettiva
                        genera_messaggio(stream_fd , MSG_REGISTRA_UTENTE , strlen(prompt_second) , prompt_second);
                                
                        break;
            case 'p':   //caso proponi parola

                        if(!registrato){
                            printf("Utente non ancora registrato\n");
                            continue;
                        }

                        if(prompt_second == NULL){
                            printf("Errore non hai specificato la parola...\n");
                            continue;
                        }

                        if(strlen(prompt_second) > 16 ){
                            printf("Errore secondoo input troppo lungo...\n");
                            continue;
                        }

                        if(!check_qu(prompt_second)) continue;
                        
                        printf("la tua parola è : %s \n" , prompt_second); 
                        genera_messaggio(stream_fd , MSG_PAROLA , strlen(prompt_second) , prompt_second);
                        printf("MESSAGGIO INVIATO\n");

                        break;
            case 'e':   //caso exit pulisco memoria
                        if(prompt_second != NULL){
                            printf("Errore troppi argomenti passati al prompt...\n");
                            continue;
                        }
                        printf("CONTROLLORE : Il gioco è finito andate in pace \n");
                        SYSC(retvalue, close(stream_fd), "nella close");
                        free(prompt);
                        free(token);
                        free(msg_bacheca);
                        exit(EXIT_SUCCESS);
            
            case 's':   //caso show bacheca

                        if(!registrato){
                            printf("Utente non ancora registrato\n");
                            continue;
                        }

                        if(prompt_second != NULL){
                            printf("Errore troppi argomenti passati al prompt...\n");
                            continue;
                        }
                        genera_messaggio(stream_fd , MSG_SHOW_BACHECA , 0 , NULL);
                        break;
            case 'c':   //caso cancella utente

                        if(!registrato){
                            printf("Utente non ancora registrato\n");
                            continue;
                        }

                        if(prompt_second != NULL){
                            printf("Errore troppi argomenti passati al prompt...\n");
                            continue;
                        }

                        genera_messaggio(stream_fd , MSG_CANCELLA_UTENTE , 0 , NULL);
                        break;

            case 'l': //caso login utente

                        if(prompt_second == NULL){
                            printf("Errore non hai specificato il nome...\n");
                            continue;
                        }
                        genera_messaggio(stream_fd , MSG_LOGIN_UTENTE , strlen(prompt_second) , prompt_second);
                        continue;

            default : //caso defaukt opzione non valida
                        printf("opzione non valida\n");
                        continue;
        }


    
    }

    //free(prompt_first);
    //free(prompt_second); 
    exit(EXIT_SUCCESS);
}
