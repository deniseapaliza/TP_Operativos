#include "swap_utils.h"





int SWAP_FILE_SIZE;
int BLOCK_SIZE;
char* SWAP_FILE_PATH;


t_log* logger; 
t_config* config;
int fd_kernel_memory; 

FILE *swap_file;




