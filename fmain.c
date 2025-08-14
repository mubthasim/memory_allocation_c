//v24be6m11-MUBTHASIM BIN MOOSA
#include <stdio.h>
#include <string.h>

#define RAM_SIZE    102400   // 100 KB
#define ALIGN       4        // memory allocation by 4 bytes
#define MAX_ALLOCS  100      // allocations possible in mem[] array
typedef unsigned char u8;
typedef unsigned int u32;

typedef struct block {
    u32 size;    // allocated memory size
    u32 free;    // 1=free, 0=allocated
    struct block *next;         // next block adr in memory
} Blk;

u8 ram[RAM_SIZE];
Blk *head = NULL;
int *mem[MAX_ALLOCS] = {0}; // initializing to NULL pointer

// sizing using ALIGN multiple
u32 a_size(u32 n) {
    u32 k = (n + (ALIGN - 1)) & ~(ALIGN - 1);
    return k;
}

// Init memory with one block
void mem_init(void) {
    head = (Blk *)ram;
    head->size = RAM_SIZE - sizeof(Blk); // size of blk is reduced
    head->free = 1;
    head->next = NULL;
}

// Split the block if it meet requirement
void split(Blk *b, u32 s) {
    if (b->size >= s + sizeof(Blk) + ALIGN) {
        Blk *n = (Blk *)((u8 *)(b + 1) + s);
        n->size  = b->size - s - sizeof(Blk);
        n->free  = 1;
        n->next  = b->next;
        b->size  = s;
        b->next  = n;
    }
}

//  Move all allocated blocks to start(free to last)
void arrange(void) {
    Blk *blocks[MAX_ALLOCS];
    int count = 0;
    Blk *curr = head;
    while (curr && count < MAX_ALLOCS) {
        blocks[count++] = curr;
        curr = curr->next;
    }

    u8 *pos = ram;
    Blk *prev_alloc = NULL;
    int l_count = 0;
    for (int i = 0; i < count; i++) {
        if (!blocks[i]->free) {
            u32 total = sizeof(Blk) + blocks[i]->size;
            if (pos != (u8 *)blocks[i]) {
                memmove(pos, blocks[i], total);
            }
            Blk *newb = (Blk *)pos;
            newb->free = 0;
            newb->next = NULL;
            if (prev_alloc) {
                prev_alloc->next = newb;
            } else {
                head = newb;
            }
            prev_alloc = newb;

            void *old_data = blocks[i] + 1;
            for (int m = 0; m < MAX_ALLOCS; m++) {
                if (mem[m] == old_data) {
                    mem[m] = (int *)(newb + 1);
                }
            }
            pos += total;
            l_count++;
        }
    }

    if (l_count > 0) {
        Blk *freeb = (Blk *)pos;
        u32 free_bytes = ram + RAM_SIZE - pos;
        freeb->size = free_bytes - sizeof(Blk);
        freeb->free = 1;
        freeb->next = NULL;
        if (prev_alloc) {
            prev_alloc->next = freeb;
        }
    } else {
        head = (Blk *)ram;
        head->size = RAM_SIZE - sizeof(Blk);
        head->free = 1;
        head->next = NULL;
    }
}

// memory allocation
int *allocate(u32 size) {
    if (size == 0) 
        return NULL;
    size = a_size(size);

    // Search first vacancy
    Blk *curr = head;
    while (curr) {
        if (curr->free && curr->size >= size) {
            split(curr, size);
            curr->free = 0;
            for (int i = 0; i < MAX_ALLOCS; i++)
                if (!mem[i])
		{
			mem[i] = (int *)(curr + 1);
			break;
		}
            return (int *)(curr + 1);
        }
        curr = curr->next;
    }

    arrange();

    // Retry allocation
    curr = head;
    while (curr) {
        if (curr->free && curr->size >= size) {
            split(curr, size);
            curr->free = 0;
            for (int i = 0; i < MAX_ALLOCS; i++)
                if (!mem[i]) 
		{ 
			mem[i] = (int *)(curr + 1);
			break;
		}
            return (int *)(curr + 1);
        }
        curr = curr->next;
    }
    return NULL; // still can't fit
}

void deallocate(int *ptr) {
    if (!ptr) return;
    Blk *b = ((Blk *)ptr) - 1;
    if (b->free) 
    return; // already free
    b->free = 1;
    // Remove from mem[]
    for (int i = 0; i < MAX_ALLOCS; i++)
        if (mem[i] == ptr) 
	mem[i] = NULL;
    arrange();
}

void print_mem(void) {
    Blk *curr = head;
    int i = 0;
    printf("\n--------Memory Layout------\n");
    while (curr) {
        printf("Block %d: size=%u free=%d\n",i, curr->size, curr->free);
        curr = curr->next;
        i++;
    }
}

int main(void) {
    mem_init();

    print_mem();
    mem[0] = allocate(8);
    print_mem();
    mem[1] = allocate(16);
    print_mem();
    mem[2] = allocate(8);

    print_mem();

    // Free middle block
    deallocate(mem[1]);
    print_mem();
    // Try to allocate a huge block
    mem[3] = allocate(102336); 
    printf("\nallocated?? %s\n", mem[3] ? "OK" : "FAIL");

    print_mem();

    return 0;
}
