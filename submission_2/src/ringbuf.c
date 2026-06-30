#include "../include/ringbuf.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>

void ringbuffer_init(rbctx_t *context, void *buffer_location, size_t buffer_size) {
    context->begin = (uint8_t*)buffer_location;
    context->end = (uint8_t*)buffer_location + buffer_size;
    context->write = context->begin;
    context->read = context->begin;

    pthread_mutex_init(&context->mtx, NULL);
    pthread_cond_init(&context->sig, NULL);
}

int ringbuffer_write(rbctx_t *context, void *message, size_t message_len) {
    pthread_mutex_lock(&context->mtx);
    size_t distance;
    if (context->read <= context->write) {
        distance = (context->end - context->write) + (context->read - context->begin) - 1;
    } else {
        distance = (context->read - context->write) - 1;
    }
    struct timespec time;
    clock_gettime(CLOCK_REALTIME, &time);
    time.tv_sec += 1; // Warte maximal 1 Sekunde
    // Überprüfen, ob genügend Platz vorhanden ist
    while (distance < message_len + sizeof(size_t)) {
        // Buffer ist voll, warten bis Platz frei wird
        
        int rc = pthread_cond_timedwait(&context->sig, &context->mtx, &time);
        if (rc == ETIMEDOUT) {
            pthread_mutex_unlock(&context->mtx);
            return RINGBUFFER_FULL;
        }

        if (context->read <= context->write) {
            distance = (context->end - context->write) + (context->read - context->begin) - 1;
        } else {
            distance = (context->read - context->write) - 1;
        }
    }

    // Schreiben der Nachrichtenlänge
    for (size_t i = 0; i < sizeof(size_t); i++) {
        *(context->write) = ((uint8_t*)&message_len)[i];
        context->write++;
        if (context->write == context->end) {
            context->write = context->begin;
        }
    }

    // Schreiben der Nachricht
    uint8_t *msg = (uint8_t *)message;
    for (size_t i = 0; i < message_len; i++) {
        *(context->write) = *(msg + i);
        context->write++;
        if (context->write == context->end) {
            context->write = context->begin;
        }
    }

    pthread_cond_signal(&context->sig);
    pthread_mutex_unlock(&context->mtx);
    return SUCCESS;
}

int ringbuffer_read(rbctx_t *context, void *buffer, size_t *buffer_len_ptr) {
    pthread_mutex_lock(&context->mtx);
    struct timespec time;
    clock_gettime(CLOCK_REALTIME, &time);
    time.tv_sec += 1; // Warte maximal 1 Sekunde
    while (context->read == context->write) {
        // Buffer ist leer, warten bis etwas geschrieben wird
        
        int rc = pthread_cond_timedwait(&context->sig, &context->mtx, &time);
        if (rc == ETIMEDOUT) {
            pthread_mutex_unlock(&context->mtx);
            return RINGBUFFER_EMPTY;
        }
    }

    // Lesen der Nachrichtenlänge
    uint64_t message_len = 0;
    for (size_t i = 0; i < sizeof(size_t); i++) {
        ((uint8_t*)&message_len)[i] = *(context->read);
        context->read++;
        if (context->read == context->end) {
            context->read = context->begin;
        }
    }

    if (*buffer_len_ptr < message_len) {
        pthread_mutex_unlock(&context->mtx);
        return OUTPUT_BUFFER_TOO_SMALL;
    }

    // Lesen der Nachricht
    uint8_t *buf = (uint8_t *)buffer;
    for (size_t i = 0; i < message_len; i++) {
        *(buf + i) = *(context->read);
        context->read++;
        if (context->read == context->end) {
            context->read = context->begin;
        }
    }

    *buffer_len_ptr = message_len; // Aktualisieren der gelesenen Nachrichtenlänge

    pthread_cond_signal(&context->sig);
    pthread_mutex_unlock(&context->mtx);
    return SUCCESS;
}

void ringbuffer_destroy(rbctx_t *context) {
    pthread_mutex_destroy(&context->mtx);
    pthread_cond_destroy(&context->sig);
}
