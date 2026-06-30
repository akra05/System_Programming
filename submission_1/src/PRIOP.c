#include "../lib/PRIOP.h"
#include <stdio.h>

static queue_object *PRIOP_queue;
//You can add more global variables here
void sort_queue_priop(queue_object *queue) {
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
process *PRIOP_tick(process *running_process)
{
    
    if (running_process == NULL || running_process->time_left == 0) {
        if(PRIOP_queue->next==NULL){
            return NULL;
        }
        sort_queue_priop(PRIOP_queue);
        queue_poll(PRIOP_queue);
        
        process *next_process = (process*)queue_peek(PRIOP_queue);
        
        if (next_process != NULL) {
            
            running_process = next_process;
        }
        else{
            return NULL;
        }
    }

    if (running_process != NULL) {
        running_process->time_left--;
    }

    return running_process;
}

int PRIOP_startup()
{
	// TODO
	PRIOP_queue = new_queue();
	if(PRIOP_queue == NULL ){
		return 1;
	}
	return 0;
}

process *PRIOP_new_arrival(process *arriving_process, process *running_process)
{
	// TODO
	if(arriving_process == NULL){
		return running_process;
	}
	if(PRIOP_queue == NULL){
		return running_process;
	}

	queue_add(arriving_process,PRIOP_queue);
		
	
	if(running_process == NULL || arriving_process->priority > running_process->priority ){
		return arriving_process;
	}
	return running_process;
}

void PRIOP_finish()
{
	// TODO
	free_queue(PRIOP_queue);
}
