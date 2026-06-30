#include "../lib/MLF.h"
#include <stdio.h>

static queue_object **MLF_queues;
static int layer = 4;
static int quantum;
static int quantum_counter;
static int current_layer = 0;
//You can add more global variables here

//Ich habe in meiner Lösung den nicht von mir erstellten Code von Bubble Sort benutzt
 
void sort_queue_MLF_prio(queue_object *queue) {
    if (queue == NULL) return;  

    for (queue_object *i = queue; i != NULL; i = i->next) {
        if (i->object == NULL) continue; 

        for (queue_object *j = i->next; j != NULL; j = j->next) {
            if (j->object == NULL) continue;  

            process *process_i = (process *)i->object;
            process *process_j = (process *)j->object;

            if (process_i->priority > process_j->priority) {
                // Swap processes
                process *temp = i->object;
                i->object = j->object;
                j->object = temp;
            }
        }
    }
}
int my_pow(int number,int exponent){
	int result = 1;
	for(int i = 0;i<exponent;i++){
		result *= number;
	}
	return result;
}

process *MLF_tick(process *running_process) {
    
    quantum_counter++;

    if (running_process == NULL || running_process->time_left == 0 || quantum == quantum_counter) {
        
    
        if (running_process != NULL && running_process->time_left > 0) {
            if (current_layer + 1 < layer) {
                queue_add(running_process, MLF_queues[current_layer + 1]);
            }
            else{
                queue_add(running_process,MLF_queues[layer-1]);
            } 
        }
        running_process = NULL;
        for (int i = 0; i < layer; i++) {
            if (MLF_queues[i]->next != NULL) {
                sort_queue_MLF_prio(MLF_queues[i]);
                
                process* candidate = queue_poll(MLF_queues[i]);
                while (candidate != NULL && candidate->time_left <= 0) {
                    candidate = queue_poll(MLF_queues[i]);
                }
                if (candidate != NULL && candidate->time_left > 0) {
                    running_process = candidate;
                    current_layer = i;
                    quantum = my_pow(2, i);
                    if(current_layer==layer-1){
                        quantum = running_process->time_left;
                    }
                    break;
                }
            }
        }
        
        if (running_process == NULL) {
            return NULL;
        }
        quantum_counter = 0;
    }

    if (running_process != NULL) {
        running_process->time_left--;
    }

    return running_process;
}


int MLF_startup()
{
	// TODO
	
	quantum_counter = 0;
	quantum = 1;
	MLF_queues = malloc(layer * sizeof(queue_object*));
	for(int i = 0;i<layer;i++){
		MLF_queues[i] = new_queue();
		if(MLF_queues[i] == NULL){
			return 1;
		}
	}
	return 0;
}



process *MLF_new_arrival(process *arriving_process, process *running_process)
{
	// TODO
	if(arriving_process!=NULL){
		queue_add(arriving_process,MLF_queues[0]);
	}
	
	return running_process;
}

void MLF_finish()
{
	// TODO
	for(int i = 0;i<layer;i++){
		free_queue(MLF_queues[i]);
	}
	
}
