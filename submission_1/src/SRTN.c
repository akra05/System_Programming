#include "../lib/SRTN.h"

static queue_object *SRTN_queue;
//You can add more global variables here

void sort_queue_srtn(queue_object *queue) {
    if (queue == NULL) return;  

    for (queue_object *i = queue; i != NULL; i = i->next) {
        if (i->object == NULL) continue; 

        for (queue_object *j = i->next; j != NULL; j = j->next) {
            if (j->object == NULL) continue;  

            process *process_i = (process *)i->object;
            process *process_j = (process *)j->object;

            if (process_i->time_left < process_j->time_left) {
                // Swap processes
                process *temp = i->object;
                i->object = j->object;
                j->object = temp;
            }
        }
    }
}
process *SRTN_tick(process *running_process)
{
    
    if (running_process == NULL || running_process->time_left == 0) {
        if(SRTN_queue->next==NULL){
            return NULL;
        }
        sort_queue_srtn(SRTN_queue);
        queue_poll(SRTN_queue);
        
        process *next_process = (process*)queue_peek(SRTN_queue);
        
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

int SRTN_startup()
{
	// TODO
	SRTN_queue = new_queue();
	if(SRTN_queue == NULL ){
		return 1;
	}
	return 0;
}

process *SRTN_new_arrival(process *arriving_process, process *running_process)
{
	// TODO
	if(arriving_process == NULL){
		return running_process;
	}
	if(SRTN_queue == NULL){
		return running_process;
	}

	queue_add(arriving_process,SRTN_queue);
		
	
	if(running_process == NULL || arriving_process->time_left < running_process->time_left ){
		return arriving_process;
	}
	return running_process;
}

void SRTN_finish()
{
	// TODO
	free_queue(SRTN_queue);
}
