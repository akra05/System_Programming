#include "../lib/HRRN.h"

static queue_object *HRRN_queue;
static float rr;
static int CPU_Time;
//You can add more global variables and structs here

float calculate_rr(HRRN_process *p) {
    int wait_time = CPU_Time - p->this_process->start_time;
    return (float)wait_time / p->this_process->time_left;
}
void sort_queue(queue_object *queue) {
    if (queue == NULL) return;  

    for (queue_object *i = queue; i != NULL; i = i->next) {
        if (i->object == NULL) continue; 

        for (queue_object *j = i->next; j != NULL; j = j->next) {
            if (j->object == NULL) continue;  

            HRRN_process *process_i = (HRRN_process *)i->object;
            HRRN_process *process_j = (HRRN_process *)j->object;

            if (process_i->rr > process_j->rr) {
                // Swap processes
                process *temp = i->object;
                i->object = j->object;
                j->object = temp;
            }
        }
    }
}

process *HRRN_tick(process *running_process) {
	//TODO
    CPU_Time++;
    
    if (running_process == NULL || running_process->time_left == 0) {
        
        queue_object *current = HRRN_queue->next;
		while (current != NULL) {
    		HRRN_process *p = (HRRN_process *)current->object;
   	 		p->rr = calculate_rr(p);
    		if (current->next != NULL) {
        		current = current->next;
    		} 
			else {
        		break; 
    		}
		}


        sort_queue(HRRN_queue);

        HRRN_process *next_hrrn_process = (HRRN_process *)queue_poll(HRRN_queue);
        if (next_hrrn_process != NULL) {
            running_process = next_hrrn_process->this_process;
            free(next_hrrn_process); 
        } else {
            running_process = NULL;
        }
		
    }

    if (running_process != NULL) {
        running_process->time_left--;
    }

    return running_process;
}

int HRRN_startup()
{
	// TODO
	CPU_Time = 0;
	HRRN_queue = new_queue();
	if(HRRN_queue == NULL){
		return 1;
	}
	return 0;
}

process *HRRN_new_arrival(process *arriving_process, process *running_process) {
    if (arriving_process != NULL) {
        HRRN_process *new_hrrn_process = (HRRN_process *)malloc(sizeof(HRRN_process));
        new_hrrn_process->this_process = arriving_process;
        new_hrrn_process->waiting_time = 0;  
        new_hrrn_process->rr = 0;            
        
        queue_add(new_hrrn_process, HRRN_queue);
    }
    return running_process;
}

void HRRN_finish()
{
	// TODO
	free_queue(HRRN_queue);
}
