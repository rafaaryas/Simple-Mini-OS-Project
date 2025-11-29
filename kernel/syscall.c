#include "syscall.h"
#include "driver.h"

// =====================================
// VGA Display Functions
// =====================================
#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define WHITE_ON_BLACK 0x0F

static uint16_t* const vga_buffer = (uint16_t*)VGA_ADDRESS;
static int cursor_pos = 0;

static void vga_clear(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = ((uint16_t)WHITE_ON_BLACK << 8) | ' ';
    }
    cursor_pos = 0;
}

static void vga_putchar(char c) {
    if (c == '\n') {
        cursor_pos = (cursor_pos / VGA_WIDTH + 1) * VGA_WIDTH;
    } else if (c == '\t') {
        cursor_pos = (cursor_pos + 4) & ~3;
    } else if (c == '\b') {
        if (cursor_pos > 0) {
            cursor_pos--;
            vga_buffer[cursor_pos] = ((uint16_t)WHITE_ON_BLACK << 8) | ' ';
        }
    } else {
        vga_buffer[cursor_pos] = ((uint16_t)WHITE_ON_BLACK << 8) | c;
        cursor_pos++;
    }
    
    // Scroll if needed
    if (cursor_pos >= VGA_WIDTH * VGA_HEIGHT) {
        // Shift all lines up
        for (int i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++) {
            vga_buffer[i] = vga_buffer[i + VGA_WIDTH];
        }
        // Clear last line
        for (int i = VGA_WIDTH * (VGA_HEIGHT - 1); i < VGA_WIDTH * VGA_HEIGHT; i++) {
            vga_buffer[i] = ((uint16_t)WHITE_ON_BLACK << 8) | ' ';
        }
        cursor_pos = VGA_WIDTH * (VGA_HEIGHT - 1);
    }
}

// =====================================
// Simple Memory Management
// =====================================
#define HEAP_SIZE 4096
static uint8_t heap[HEAP_SIZE];
static uint32_t heap_offset = 0;

typedef struct {
    uint32_t size;
    uint8_t in_use;
} HeapBlock;

static void heap_init(void) {
    heap_offset = 0;
    for (int i = 0; i < HEAP_SIZE; i++) {
        heap[i] = 0;
    }
}

// =====================================
// Simple Task Management
// =====================================
#define MAX_TASKS 8

typedef struct {
    int id;
    void (*func)(void);
    int priority;
    uint8_t active;
} Task;

static Task tasks[MAX_TASKS];
static int task_count = 0;

static void task_init(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        tasks[i].id = -1;
        tasks[i].func = 0;
        tasks[i].priority = 0;
        tasks[i].active = 0;
    }
    task_count = 0;
}

// =====================================
// Simple Timer
// =====================================
static uint32_t system_ticks = 0;

static void increment_tick(void) {
    system_ticks++;
}

// =====================================
// System Call Implementations
// =====================================

void sys_print(const char* str) {
    if (!str) return;
    
    while (*str) {
        vga_putchar(*str);
        str++;
    }
}

int sys_read(char* buffer, int max_len) {
    // Simple keyboard input simulation
    // In real implementation, this would read from keyboard buffer
    if (!buffer || max_len <= 0) return -1;
    
    // For now, just return empty string
    buffer[0] = '\0';
    return 0;
}

void* sys_allocate(uint32_t size) {
    if (size == 0 || heap_offset + size + sizeof(HeapBlock) > HEAP_SIZE) {
        return 0; // NULL
    }
    
    HeapBlock* block = (HeapBlock*)(heap + heap_offset);
    block->size = size;
    block->in_use = 1;
    
    void* ptr = heap + heap_offset + sizeof(HeapBlock);
    heap_offset += sizeof(HeapBlock) + size;
    
    return ptr;
}

void sys_free(void* ptr) {
    if (!ptr) return;
    
    // Find block header
    HeapBlock* block = (HeapBlock*)((uint8_t*)ptr - sizeof(HeapBlock));
    
    // Verify it's in heap range
    if ((uint8_t*)block >= heap && (uint8_t*)block < heap + HEAP_SIZE) {
        block->in_use = 0;
    }
}

int sys_create_task(void (*task_func)(void), int priority) {
    if (!task_func || task_count >= MAX_TASKS) {
        return -1;
    }
    
    for (int i = 0; i < MAX_TASKS; i++) {
        if (!tasks[i].active) {
            tasks[i].id = i;
            tasks[i].func = task_func;
            tasks[i].priority = priority;
            tasks[i].active = 1;
            task_count++;
            return i;
        }
    }
    
    return -1;
}

void sys_exit_task(void) {
    // In real implementation, this would remove current task
    // For now, just decrement counter
    if (task_count > 0) {
        task_count--;
    }
}

uint32_t sys_get_time(void) {
    return system_ticks;
}

// =====================================
// System Call Handler
// =====================================
void syscall_handler(uint32_t syscall_num, uint32_t arg1, uint32_t arg2, uint32_t arg3) {
    (void)arg3; // unused for now
    
    switch (syscall_num) {
        case SYSCALL_PRINT:
            sys_print((const char*)arg1);
            break;
            
        case SYSCALL_READ:
            sys_read((char*)arg1, (int)arg2);
            break;
            
        case SYSCALL_ALLOCATE:
            // Return value would need to be handled differently in real syscall
            sys_allocate((uint32_t)arg1);
            break;
            
        case SYSCALL_FREE:
            sys_free((void*)arg1);
            break;
            
        case SYSCALL_CREATE_TASK:
            sys_create_task((void (*)(void))arg1, (int)arg2);
            break;
            
        case SYSCALL_EXIT_TASK:
            sys_exit_task();
            break;
            
        case SYSCALL_GET_TIME:
            // Return system_ticks
            break;
            
        default:
            sys_print("[SYSCALL] Unknown syscall number\n");
            break;
    }
}

// =====================================
// Initialization
// =====================================
void syscall_init(void) {
    vga_clear();
    heap_init();
    task_init();
    system_ticks = 0;
}

// =====================================
// Utility Functions
// =====================================
void sys_print_int(int num) {
    if (num == 0) {
        vga_putchar('0');
        return;
    }
    
    if (num < 0) {
        vga_putchar('-');
        num = -num;
    }
    
    char buffer[12];
    int i = 0;
    
    while (num > 0) {
        buffer[i++] = '0' + (num % 10);
        num /= 10;
    }
    
    // Print in reverse
    while (i > 0) {
        vga_putchar(buffer[--i]);
    }
}

void sys_print_hex(uint32_t num) {
    const char* hex = "0123456789ABCDEF";
    sys_print("0x");
    
    for (int i = 28; i >= 0; i -= 4) {
        vga_putchar(hex[(num >> i) & 0xF]);
    }
}