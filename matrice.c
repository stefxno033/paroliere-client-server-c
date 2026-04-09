#include "macro.h"




    //creazione matrice tramite puntatore di puntatore (array dinamico)

    // 1. Array Normale (Array Statico) 
    // Un array normale (o array statico) ha una dimensione fissa che viene definita al momento della dichiarazione.
    // Caratteristiche: Dimensione fissa: La dimensione dell'array è definita al momento della compilazione e non può essere modificata durante l'esecuzione.
    // Memoria sulla pila (stack): La memoria per un array normale viene allocata sulla pila. Quando la variabile esce dallo scope (ad esempio, quando si esce dalla funzione che lo contiene), la memoria viene liberata automaticamente.
    // Efficienza: Poiché la memoria è allocata sulla pila, gli array normali sono veloci ed efficienti, ma la dimensione è limitata dalla quantità di memoria disponibile sulla pila.
    // Accesso rapido: L'accesso agli elementi di un array normale è molto veloce, poiché la memoria è contigua e la dimensione è nota in anticipo.
    
    // 2. Array dinamico
    // Caratteristiche: Dimensione variabile: La dimensione dell'array può essere determinata durante l'esecuzione, il che è utile quando non si conosce a priori quanta memoria è necessaria.
    // Memoria sul heap: La memoria per un array dinamico viene allocata sul heap, e ciò significa che è necessario gestire manualmente l'allocazione e la deallocazione della memoria (utilizzando free() per liberare la memoria).
    // Flessibilità: Gli array dinamici sono molto più flessibili, ma richiedono una gestione attenta della memoria per evitare memory leaks (perdite di memoria).
    // Possibilità di ridimensionare: È possibile ridimensionare un array dinamico usando realloc(), che permette di modificare la dimensione dell'array durante l'esecuzione.

    // **matrix puntatore che punta a 4 puntatori
    // matrix[i] puntatore che punta ad array 
    // matrix[i][j] valore della cella i

    //malloc alloca spazio dinamicamente sul heap
    // dealloca spazio occupato sul heap

    //n costante indica grandezza matrice
    //Lptr = grandezze puntatore


int main(int argc , char* argv[]){
    
    
    char* nome_server = argv[1];
    int porta_server = atoi(argv[2]);
   
    int opt; //perchè la get_optlong restituisce intero che rappresenta m o d o s o z in questo caso
    char* file_matrice = NULL; //opzionale
    //variabile tempo_partita definita in macro.c
    int seed = time(NULL); //per generatore matrici
    char *file_dizionario = NULL; //file del dizionario
    //int tempo_disconnessione globale 


    if(argc < 2){

        printf("numero di parametri errato minore di 2 \n");
		exit(EXIT_FAILURE);

    }

    //lettura dizionario
    int dizionario_fd,retvalue;
    char dizionario_buf[BYTE_LETTI];

    // Definizione delle opzioni lunghe
    struct option long_options[] = {
        {"matrici", required_argument, NULL, 'm'},       // --matrici data_filename
        {"durata", required_argument, NULL, 'd'},        // --durata durata_in_minuti
        {"seed", required_argument, NULL, 's'},          // --seed rnd_seed
        {"diz", required_argument, NULL, 'z'},           // --diz dizionario
        {"disconetti-dopo" , required_argument , NULL , 'e'}, // --disconetti tempo_in_minuti
        {0, 0, 0, 0}  // Fine dell'array
    };

    /*struct option {
        const char *name;      //Il nome dell'opzione 
        int has_arg;           // Indica se l'opzione richiede un argomento o no
        int *flag;             // Se != NULL, il valore di 'val' viene memorizzato in *flag
        int val;               // Il valore restituito se l'opzione è trovata
    };
    */

    while((opt = getopt_long(argc , argv , "m:d:s:z:e" , long_options , NULL)) != -1){
        switch (opt)
        {
        case 'm':
            file_matrice = optarg;
            break;
        case 'd':
            durata_partita = atoi(optarg); //atoi converte un int sotto forma di stringa in int //è globale
            break;
        case 's': 
            seed = atoi(optarg);
            break;
        case 'z':
            file_dizionario = optarg;
            break;
        case 'e':
            tempo_disconnessione = atoi(optarg);
            break;
        case '?':
            printf("Errore nei parametri:\n");
            printf("Formato corretto:  ./paroliere_srv nome_server porta_server [--matrici data_filename] [--durata durata_in_minuti] [--seed rnd_seed] [--diz dizionario]\n");
        default:
            break;
        }
    }
    //check parametri
    printf("PARAMETRI PASSATI : \n");
    if (file_matrice) printf("File matrici: %s\n", file_matrice);
    if (durata_partita) printf("Durata partita: %d minuti\n", durata_partita);
    if (seed) printf("Seed: %d\n", seed);
    if (file_dizionario) printf("Dizionario: %s\n", file_dizionario);
    if (tempo_disconnessione) printf("Tempo di disconessione: %d minuti\n", tempo_disconnessione);
    

    //imposto durata partita in secondi
    durata_partita *= 60;
    tempo_disconnessione *= 60;

    srand(seed); //imposto seed personalizzato se inserito oppure quello di default; (per generazione casuale matrice) 

    //creazione dizionario
    
    struct stat dizionario_info; //definita nella libreria stat contiene informazioni sul file 
    SYSC(dizionario_fd , open(file_dizionario , O_RDONLY), "errore open file sorgente" ); //file aperto in sola lettura con puntatore (offset) all'inizio
    SYSC(retvalue , stat(file_dizionario , &dizionario_info ) , "errore stat file dizionario");
    //alloco spazio per dizionario
    root= create_node();
    
    
   
    char word[MAX_P_LENGTH];  // Buffer per le parole lette
    int k = 0; //iteratore per word buffer nel dizionario
    
    
    while((retvalue = read(dizionario_fd , dizionario_buf , BYTE_LETTI)) != 0 ){
        if(retvalue == -1){
            perror("nella read del file del dizionario");
            exit(errno);
        }  
       

        for (int i = 0; i < retvalue; i++) {
            char c = dizionario_buf[i];

            //se è un carattere corretto lo aggiungo 
            if (c >= 'a' && c <= 'z') {
                if (k < MAX_P_LENGTH - 1) {//non potrà mai accadere
                    word[k++] = c;
                }
            }else if (c == '\n' || c == ' ') {//fine parola
                if (k > 0) {
                    word[k] = '\0';  //elemento che indica parola terminate
                    insert(root, word);  
                    //printf("Inserita la parola: %s\n", word); 
                    k = 0;  
                }
            }
        }
     
        
    }
    printf("dizionario caricato \n");

    SYSC(retvalue , close(dizionario_fd) , "nella close del file");
    
    //..........................................//
    
    server(nome_server, porta_server, root, seed , file_matrice );

    
}

