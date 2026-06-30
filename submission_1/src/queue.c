#include "../lib/queue.h"
#include <stdlib.h>
#include <stdio.h>

int queue_add(void *new_object, queue_object *queue)
{
	// TODO
	queue_object *new_queue_element = (queue_object*)malloc(sizeof(queue_object));
	new_queue_element->object = new_object;
	new_queue_element->next = queue->next;
	queue->next = new_queue_element;
	if(queue->next == NULL){
		return 1;
	}
	return 0;
}

void *queue_poll(queue_object *queue)
{
	// TODO
	if(queue->next==NULL){
		return NULL;
	}
	queue_object *get_previous = NULL;
	while(queue->next != NULL){
		get_previous = queue;
		queue = queue->next;
	}
	void *return_object = queue->object; 

	free(queue);
	get_previous->next = NULL;
	
	return return_object;
}

queue_object *new_queue()
{
	// TODO
	queue_object *queue = (queue_object*)malloc(sizeof(queue_object));
	queue->next = NULL;
	queue->object = NULL;
	return queue;
}

void free_queue(queue_object *queue)
{
	// TODO
	if(queue!=NULL){
		queue_object *next = NULL;
		while(queue->next != NULL){
			next = queue->next;
			free(queue);
			queue = next;
		}
		free(queue);
	}
	
}

void *queue_peek(queue_object *queue)
{
	// TODO
	if(queue->next==NULL){
		return NULL;
	}
	while(queue->next != NULL){
		queue = queue->next;
	}
	return queue->object;
}

