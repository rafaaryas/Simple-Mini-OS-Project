#ifndef SYSCALL_H
#define SYSCALL_H

#include <stdint.h>

// System call numbers
#define SYSCALL_PRINT       1
#define SYSCALL_READ        2
#define SYSCALL_ALLOCATE    3
#define SYSCALL_FREE        4
#define SYSCALL_CREATE_TASK 5
#define SYSCALL_EXIT_TASK   6
#define SYSCALL_GET_TIME    7

// System call interface functions
void sys_print(const char* str);
int sys_read(char* buffer, int max_len);
void* sys_allocate(uint32_t size);
void sys_free(void* ptr);
int sys_create_task(void (*task_func)(void), int priority);
void sys_exit_task(void);
uint32_t sys_get_time(void);

// Utility functions
void sys_print_int(int num);
void sys_print_hex(uint32_t num);

// Initialization
void syscall_init(void);

// Internal syscall handler
void syscall_handler(uint32_t syscall_num, uint32_t arg1, uint32_t arg2, uint32_t arg3);

#endif