#include "../lib/LCFS.h"

static queue_object *LCFS_queue;
static queue_object *Start_node;

//You can add more global variables here

int LCFS_startup()
{
	// TODO
	LCFS_queue = new_queue();
	Start_node = LCFS_queue;
	if(LCFS_queue == NULL){
		return 1;
	}
	return 0;
}

process *LCFS_tick(process *running_process)
{
	// TODO
	if (running_process == NULL || running_process->time_left == 0) {
		if(LCFS_queue->next != NULL ){
			
			running_process = LCFS_queue->next->object;
			LCFS_queue = LCFS_queue->next;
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

process *LCFS_new_arrival(process *arriving_process, process *running_process)
{
	// TODO
	if (arriving_process != NULL) {
		queue_add(arriving_process, LCFS_queue);
		
	}
	return running_process;
	
}

void LCFS_finish()
{
	// TODO
	free_queue(Start_node);
	
}
