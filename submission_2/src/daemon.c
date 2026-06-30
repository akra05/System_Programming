#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#include "../include/daemon.h"
#include "../include/ringbuf.h"

/* IN THE FOLLOWING IS THE CODE PROVIDED FOR YOU 
 * changing the code will result in points deduction */

/********************************************************************
* NETWORK TRAFFIC SIMULATION: 
* This section simulates incoming messages from various ports using 
* files. Think of these input files as data sent by clients over the
* network to our computer. The data isn't transmitted in a single 
* large file but arrives in multiple small packets. This concept
* is discussed in more detail in the advanced module: 
* Rechnernetze und Verteilte Systeme
*
* To simulate this parallel packet-based data transmission, we use multiple 
* threads. Each thread reads small segments of the files and writes these 
* smaller packets into the ring buffer. Between each packet, the
* thread sleeps for a random time between 1 and 100 us. This sleep
* simulates that data packets take varying amounts of time to arrive.
*********************************************************************/
typedef struct {
    rbctx_t* ctx;
    connection_t* connection;
} w_thread_args_t;

void* write_packets(void* arg) {
    /* extract arguments */
    rbctx_t* ctx = ((w_thread_args_t*) arg)->ctx;
    size_t from = (size_t) ((w_thread_args_t*) arg)->connection->from;
    size_t to = (size_t) ((w_thread_args_t*) arg)->connection->to;
    char* filename = ((w_thread_args_t*) arg)->connection->filename;

    /* open file */
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "Cannot open file with name %s\n", filename);
        exit(1);
    }

    /* read file in chunks and write to ringbuffer with random delay */
    unsigned char buf[MESSAGE_SIZE];
    size_t packet_id = 0;
    size_t read = 1;
    while (read > 0) {
        size_t msg_size = MESSAGE_SIZE - 3 * sizeof(size_t);
        read = fread(buf + 3 * sizeof(size_t), 1, msg_size, fp);
        if (read > 0) {
            memcpy(buf, &from, sizeof(size_t));
            memcpy(buf + sizeof(size_t), &to, sizeof(size_t));
            memcpy(buf + 2 * sizeof(size_t), &packet_id, sizeof(size_t));
            while(ringbuffer_write(ctx, buf, read + 3 * sizeof(size_t)) != SUCCESS){
                usleep(((rand() % 50) + 25)); // sleep for a random time between 25 and 75 us
            }
        }
        packet_id++;
        usleep(((rand() % (100 -1)) + 1)); // sleep for a random time between 1 and 100 us
    }
    fclose(fp);
    return NULL;
}

/* END OF PROVIDED CODE */


/********************************************************************/

/* YOUR CODE STARTS HERE */

// 1. read functionality
// 2. filtering functionality
// 3. (thread-safe) write to file functionality

typedef struct {
    rbctx_t *ctx;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    size_t *expected_packet_id;
} args_reader_t;


int filter(size_t to,size_t from,unsigned char *message,size_t message_len){
    if(from == 42 || to == 42 || to+from ==42 || to == from){
        return 0;
    }
    const char *keyword = "malicious";
    size_t keyword_len = strlen(keyword);
    size_t keyword_index = 0;
    for (size_t i = 0; i < message_len; i++) {
        if (message[i] == keyword[keyword_index]) {
            keyword_index++;
            if (keyword_index == keyword_len) {
                return 0;          
            }
        }
    }
    return 1;
}

void *read_packets(void *arg)
{
    pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);
    
    args_reader_t *args = (args_reader_t *)arg;
    rbctx_t *rbctx = args->ctx;
    pthread_mutex_t *mutex = &args->mutex;
    pthread_cond_t *cond = &args->cond;
    
    
    unsigned char buf[MESSAGE_SIZE];
    size_t from,to,packet_id;
    size_t message_len = MESSAGE_SIZE;
    pthread_mutex_lock(mutex);
    while(1){
        while (ringbuffer_read(rbctx, buf, &message_len) == RINGBUFFER_EMPTY) {
            message_len = MESSAGE_SIZE;
            pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
            usleep(1500);
            pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);
        }
        //Metadaten extrahieren
        memcpy(&from, buf, sizeof(size_t));
        memcpy(&to, buf + sizeof(size_t), sizeof(size_t));
        memcpy(&packet_id, buf + 2 * sizeof(size_t), sizeof(size_t));
        //Nachricht lesen
        size_t msg_len = message_len - 3 * sizeof(size_t);
        unsigned char *message = buf + 3 * sizeof(size_t);
        
        if (filter(to, from, message, msg_len) == 1) {
            //while (args->expected_packet_id[to] != packet_id) { pthread_cond_wait(cond, mutex);}
                
            
            printf("Paket ID %zu (aktuell: %zu)\n", packet_id, args->expected_packet_id[to]);
            // Dateinamen erstellen
            
            
            char filename[256];
            snprintf(filename, sizeof(filename), "%zu.txt", to);


            // Datei öffnen
            FILE *file = fopen(filename, "a"); 
            if (file == NULL) {
                fprintf(stderr, "Cannot open file %s\n", filename);
                continue;
            }

            // Nachricht in die Datei schreiben
            fwrite(message, 1, msg_len, file);
            fclose(file);
            //pthread_cond_broadcast(cond);
            
            
        }
        args->expected_packet_id[to]++; 
        message_len = MESSAGE_SIZE;
        pthread_mutex_unlock(mutex);
    }
    return NULL;
}






/* YOUR CODE ENDS HERE */

/********************************************************************/

int simpledaemon(connection_t* connections, int nr_of_connections) {
    // Initialize ringbuffer
    rbctx_t rb_ctx;
    size_t rbuf_size = 1024;
    void *rbuf = malloc(rbuf_size);
    if (rbuf == NULL) {
        fprintf(stderr, "Error allocating ringbuffer\n");
        return 1;
    }

    ringbuffer_init(&rb_ctx, rbuf, rbuf_size);

    /****************************************************************
    * WRITER THREADS
    * ***************************************************************/
    
    // Prepare writer thread arguments
    w_thread_args_t w_thread_args[nr_of_connections];
    for (int i = 0; i < nr_of_connections; i++) {
        w_thread_args[i].ctx = &rb_ctx;
        w_thread_args[i].connection = &connections[i];
        if (connections[i].from > MAXIMUM_PORT || connections[i].to > MAXIMUM_PORT ||
            connections[i].from < MINIMUM_PORT || connections[i].to < MINIMUM_PORT) {
            fprintf(stderr, "Port numbers %d and/or %d are too large\n", connections[i].from, connections[i].to);
            free(rbuf);
            return 1;
        }
    }

    // Start writer threads
    pthread_t w_threads[nr_of_connections];
    for (int i = 0; i < nr_of_connections; i++) {
        pthread_create(&w_threads[i], NULL, write_packets, &w_thread_args[i]);
    }

    /****************************************************************
    * READER THREADS
    * ***************************************************************/

    // Initialize mutex and condition variable
    
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&cond, NULL);
    
    
    size_t exp_packet_id[MAXIMUM_PORT] = {0};
    // Prepare reader thread arguments
    args_reader_t r_thread_args[NUMBER_OF_PROCESSING_THREADS];
    pthread_t r_threads[NUMBER_OF_PROCESSING_THREADS];
    for (int i = 0; i < NUMBER_OF_PROCESSING_THREADS; i++) {
        r_thread_args[i].ctx = &rb_ctx;
        r_thread_args[i].mutex = mutex;
        r_thread_args[i].cond = cond;
        r_thread_args[i].expected_packet_id = exp_packet_id;
        pthread_create(&r_threads[i], NULL, read_packets, &r_thread_args[i]);
    }
    
    /****************************************************************
    * CLEANUP
    * ***************************************************************/

    // Wait for writer threads to finish
    for (int i = 0; i < nr_of_connections; i++) {
        pthread_join(w_threads[i], NULL);
    }

    // Cancel reader threads and wait for them to finish
    printf("daemon: waiting for 5 seconds before canceling reading threads\n");
    sleep(5);
    for (int i = 0; i < NUMBER_OF_PROCESSING_THREADS; i++) {
        pthread_cancel(r_threads[i]);
    }
    for (int i = 0; i < NUMBER_OF_PROCESSING_THREADS; i++) {
        pthread_join(r_threads[i], NULL);
    }

    // Destroy mutex and condition variable
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);

    // Cleanup ringbuffer
    free(rbuf);
    ringbuffer_destroy(&rb_ctx);

    return 0;
}