#include "../lib/RR.h"

static queue_object *RR_queue;
static int Quantum;
static int Quantum_counter;
//You can add more global variables

process *RR_tick(process *running_process)
{
    // Increment the quantum counter
    Quantum_counter++;
    

    // Check if the current process needs to be replaced
    if (running_process == NULL || running_process->time_left == 0 || Quantum_counter == Quantum) {
        if (running_process != NULL && running_process->time_left > 0) {
            queue_add(running_process, RR_queue);
			
        }
		
		Quantum_counter = 0;
		

        
        running_process = queue_poll(RR_queue);
        
		
		
    }

    // Decrement the time left for the running process if it's not NULL
    if (running_process != NULL) {
        running_process->time_left--;
    }

    
    return running_process;
}

int RR_startup(int quantum)
{
	// TODO
	Quantum_counter = 0;
	Quantum = quantum;
	if(quantum < 1){
		Quantum = 2;
	}
	RR_queue = new_queue();
	if(RR_queue == NULL){
		return 1;
	}
	return 0;
}

process *RR_new_arrival(process *arriving_process, process *running_process)
{
	// TODO
	if(arriving_process != NULL){
		queue_add(arriving_process,RR_queue);
	}
	return running_process;
}

void RR_finish()
{
	// TODO
	free(RR_queue);
}
