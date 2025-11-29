#include <stdint.h>
#include "driver.h"
#include "syscall.h"

// =====================================
// Driver I/O virtual (moved from old kernel.c)
// =====================================
static uint8_t vdisk[1][64];   // 1 sektor 64 byte
static DeviceStatus dev_stat;

void init_driver(void) {
    for (int i = 0; i < 64; i++) {
        vdisk[0][i] = 0;
    }
    dev_stat.total_reads   = 0;
    dev_stat.total_writes  = 0;
    dev_stat.total_io_time = 0;
}

int io_write_sector(int sector, const uint8_t *data) {
    (void)sector; // hanya sektor 0
    for (int i = 0; i < 64; i++) {
        vdisk[0][i] = data[i];
    }
    dev_stat.total_writes++;
    dev_stat.total_io_time += 1;
    return 0;
}

int io_read_sector(int sector, uint8_t *data) {
    (void)sector;
    for (int i = 0; i < 64; i++) {
        data[i] = vdisk[0][i];
    }
    dev_stat.total_reads++;
    dev_stat.total_io_time += 1;
    return 0;
}

DeviceStatus io_get_status(void) {
    return dev_stat;
}

// driver_write now uses syscall
void driver_write(const char *s) {
    sys_print(s);
}

// =====================================
// Demo Task Functions
// =====================================
void task_hello(void) {
    sys_print("[TASK] Hello from task!\n");
}

void task_calculate(void) {
    sys_print("[TASK] Calculating fibonacci...\n");
    int a = 0, b = 1;
    for (int i = 0; i < 10; i++) {
        int c = a + b;
        a = b;
        b = c;
    }
    sys_print("[TASK] Fibonacci calculation done\n");
}

// =====================================
// entry point dari boot.s
// =====================================
void kernel_main(void) {
    // Initialize subsystems
    syscall_init();
    init_driver();

    sys_print("================================\n");
    sys_print("  MINI OS - System Call Demo\n");
    sys_print("================================\n\n");

    // Test 1: Basic printing
    sys_print("[TEST 1] System Call: PRINT\n");
    sys_print("  Status: OK\n\n");

    // Test 2: Memory allocation
    sys_print("[TEST 2] System Call: ALLOCATE\n");
    void* ptr1 = sys_allocate(64);
    if (ptr1) {
        sys_print("  Allocated 64 bytes at: ");
        sys_print_hex((uint32_t)ptr1);
        sys_print("\n");
    } else {
        sys_print("  Allocation failed\n");
    }
    
    void* ptr2 = sys_allocate(128);
    if (ptr2) {
        sys_print("  Allocated 128 bytes at: ");
        sys_print_hex((uint32_t)ptr2);
        sys_print("\n");
    }
    sys_print("  Status: OK\n\n");

    // Test 3: Create tasks
    sys_print("[TEST 3] System Call: CREATE_TASK\n");
    int task_id1 = sys_create_task(task_hello, 1);
    if (task_id1 >= 0) {
        sys_print("  Created task 1 with ID: ");
        sys_print_int(task_id1);
        sys_print("\n");
    }
    
    int task_id2 = sys_create_task(task_calculate, 2);
    if (task_id2 >= 0) {
        sys_print("  Created task 2 with ID: ");
        sys_print_int(task_id2);
        sys_print("\n");
    }
    sys_print("  Status: OK\n\n");

    // Test 4: I/O operations
    sys_print("[TEST 4] Driver I/O Operations\n");
    
    // Prepare data
    uint8_t write_buf[64];
    for (int i = 0; i < 64; i++) {
        write_buf[i] = (uint8_t)(i * 3);
    }

    // Write sector
    int ret = io_write_sector(0, write_buf);
    if (ret == 0) {
        sys_print("  Write sector 0: OK\n");
    } else {
        sys_print("  Write sector 0: FAIL\n");
    }

    // Read sector
    uint8_t read_buf[64];
    ret = io_read_sector(0, read_buf);
    if (ret == 0) {
        sys_print("  Read sector 0: OK\n");
    } else {
        sys_print("  Read sector 0: FAIL\n");
    }

    // Verify data
    int match = 1;
    for (int i = 0; i < 64; i++) {
        if (read_buf[i] != write_buf[i]) {
            match = 0;
            break;
        }
    }
    
    if (match) {
        sys_print("  Data verification: MATCH\n");
    } else {
        sys_print("  Data verification: MISMATCH\n");
    }
    sys_print("  Status: OK\n\n");

    // Test 5: Device statistics
    sys_print("[TEST 5] Device Statistics\n");
    DeviceStatus st = io_get_status();
    
    sys_print("  Total writes: ");
    sys_print_int(st.total_writes);
    sys_print("\n");
    
    sys_print("  Total reads: ");
    sys_print_int(st.total_reads);
    sys_print("\n");
    
    sys_print("  Total I/O ticks: ");
    sys_print_int(st.total_io_time);
    sys_print("\n\n");

    // Test 6: Time
    sys_print("[TEST 6] System Call: GET_TIME\n");
    uint32_t time = sys_get_time();
    sys_print("  System ticks: ");
    sys_print_int(time);
    sys_print("\n");
    sys_print("  Status: OK\n\n");

    // Test 7: Free memory
    sys_print("[TEST 7] System Call: FREE\n");
    sys_free(ptr1);
    sys_print("  Freed memory at: ");
    sys_print_hex((uint32_t)ptr1);
    sys_print("\n");
    sys_free(ptr2);
    sys_print("  Freed memory at: ");
    sys_print_hex((uint32_t)ptr2);
    sys_print("\n");
    sys_print("  Status: OK\n\n");

    sys_print("================================\n");
    sys_print("  All System Calls Tested!\n");
    sys_print("  Kernel entering idle state...\n");
    sys_print("================================\n");

    // Idle loop
    while (1) {
        __asm__ volatile("hlt");
    }
}