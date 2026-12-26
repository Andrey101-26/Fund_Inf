#include "allocator.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t size;
    int busy;
} Tag;

typedef struct {
    allocator_context parent;
    allocate_implementation allocate;
    deallocate_implementation deallocate;
    size_t span;
    allocator_fit_mode mode;
} Manager;

#define ALIGN _Alignof(max_align_t)
#define PAD(n) (((n)+ALIGN-1)/ALIGN*ALIGN)
#define TAG_SIZE PAD(sizeof(Tag))
#define MANAGER_SIZE PAD(sizeof(Manager))

static int mode_ok(allocator_fit_mode mode) {
    return mode==ALLOCATOR_FIT_MODE_FIRST ||
           mode==ALLOCATOR_FIT_MODE_BEST ||
           mode==ALLOCATOR_FIT_MODE_WORST;
}

static unsigned char *start(Manager *m) {
    return (unsigned char *)m+MANAGER_SIZE;
}

static Tag read_tag(const unsigned char *p) {
    Tag t;
    memcpy(&t, p, sizeof(t));
    return t;
}

// Заголовок и дескриптор в конце блока
static void write_tags(unsigned char *p, size_t size, int busy) {
    Tag t={size, busy};
    memcpy(p, &t, sizeof(t));
    memcpy(p+TAG_SIZE+size, &t, sizeof(t));
}

static unsigned char *next(unsigned char *p, Tag t) {
    return p+2*TAG_SIZE+t.size;
}

int allocator_init(allocator_context init_context, allocator_context *to_init,
    allocate_implementation allocate, deallocate_implementation deallocate,
    size_t available_space_size, allocator_fit_mode initial_fit_mode) {
    if (!to_init || available_space_size==0 || !mode_ok(initial_fit_mode) ||
        available_space_size>SIZE_MAX-MANAGER_SIZE-2*TAG_SIZE ||
        !allocate || !deallocate) {
        return 1;
    }

    size_t span=available_space_size+2*TAG_SIZE;
    size_t total=MANAGER_SIZE+span;
    allocator_block block=NULL;
    if (init_context) {
        if (allocator_malloc(init_context, total, &block)) {
            return 1;
        }
    } else {
        block=malloc(total);
    }
    Manager *m=block;
    if (!m) {
        return 1;
    }

    m->parent=init_context;
    m->allocate=allocate;
    m->deallocate=deallocate;
    m->span=span;
    m->mode=initial_fit_mode;
    write_tags(start(m), available_space_size, 0);
    *to_init=m;
    return 0;
}

int allocator_deinit(allocator_context *to_deinit) {
    if (!to_deinit || !*to_deinit) {
        return 1;
    }
    Manager *m=*to_deinit;
    if (m->parent) {
        return allocator_free(m->parent, to_deinit);
    } else {
        free(m);
    }
    *to_deinit=NULL;
    return 0;
}

static unsigned char *find_block(Manager *m, size_t size) {
    unsigned char *best=NULL;
    size_t best_size=0;
    unsigned char *end=start(m)+m->span;
    for (unsigned char *p=start(m); p<end;) {
        Tag t=read_tag(p);
        if (!t.busy && t.size>=size) {
            if (m->mode==ALLOCATOR_FIT_MODE_FIRST) {
                return p;
            }
            if (!best ||
                (m->mode==ALLOCATOR_FIT_MODE_BEST && t.size<best_size) ||
                (m->mode==ALLOCATOR_FIT_MODE_WORST && t.size>best_size)) {
                best=p;
                best_size=t.size;
            }
        }
        p=next(p, t);
    }
    return best;
}

void *boundary_allocate(void *buffer, size_t block_size) {
    Manager *m=buffer;
    if (!m || block_size==0 || block_size>SIZE_MAX-ALIGN+1) {
        return NULL;
    }
    unsigned char *p=find_block(m, block_size);
    if (!p) {
        return NULL;
    }

    Tag t=read_tag(p);
    size_t size=PAD(block_size);

    // Остаток должен вместить два дескриптора и данные
    if (size<=t.size && t.size-size>2*TAG_SIZE) {
        write_tags(p, size, 1);
        write_tags(p+2*TAG_SIZE+size, t.size-size-2*TAG_SIZE, 0);
    } else {
        write_tags(p, t.size, 1);
    }
    return p+TAG_SIZE;
}

int allocator_malloc(allocator_context context, size_t block_size,
    allocator_block *result_target) {
    if (!context || !result_target || block_size==0) {
        return 1;
    }
    Manager *m=context;
    void *p=m->allocate(m, block_size);
    if (!p) {
        return 1;
    }
    *result_target=p;
    return 0;
}

int allocator_free(allocator_context context, allocator_block *to_deallocate) {
    if (!context || !to_deallocate || !*to_deallocate) {
        return 1;
    }

    Manager *m=context;
    unsigned char *first=start(m);
    unsigned char *end=first+m->span;
    unsigned char *p=first;

    // Проверка принадлежности блока менеджеру
    while (p<end && p+TAG_SIZE!=*to_deallocate) {
        p=next(p, read_tag(p));
    }
    if (p==end) {
        return 1;
    }

    Tag t=read_tag(p);
    if (!t.busy) {
        return 1;
    }

    m->deallocate(m, *to_deallocate);
    *to_deallocate=NULL;
    return 0;
}

// Указатель уже проверен в allocator_free.
void boundary_deallocate(void *buffer, void *to_deallocate) {
    Manager *m=buffer;
    unsigned char *first=start(m);
    unsigned char *end=first+m->span;
    unsigned char *p=(unsigned char *)to_deallocate-TAG_SIZE;
    Tag t=read_tag(p);
    size_t size=t.size;
    unsigned char *right=next(p, t);
    if (right<end) {
        Tag r=read_tag(right);
        if (!r.busy) {
            size+=r.size+2*TAG_SIZE;
        }
    }

    // Левый сосед по дескриптору
    if (p!=first) {
        Tag l=read_tag(p-TAG_SIZE);
        if (!l.busy) {
            p-=l.size+2*TAG_SIZE;
            size+=l.size+2*TAG_SIZE;
        }
    }

    write_tags(p, size, 0);
}

int allocator_dump(allocator_context const custom_manager,
    void (*block_dump_callback)(allocator_context const custom_manager,
    void const *block_local_address_shift, size_t block_size,
    allocator_block_state block_state)) {
    if (!custom_manager || !block_dump_callback) {
        return 1;
    }

    Manager *m=custom_manager;
    unsigned char *first=start(m);
    unsigned char *end=first+m->span;
    for (unsigned char *p=first; p<end;) {
        Tag t=read_tag(p);
        size_t shift=(size_t)(p-first);
        block_dump_callback(custom_manager, (void const *)(uintptr_t)shift,
            t.size, t.busy ? ALLOCATOR_BLOCK_STATE_OCCUPIED :
            ALLOCATOR_BLOCK_STATE_ANCILLARY);
        p=next(p, t);
    }
    return 0;
}

int allocator_set_fit_mode(allocator_context target, allocator_fit_mode to_set) {
    if (!target || !mode_ok(to_set)) {
        return 1;
    }
    Manager *m=target;
    m->mode=to_set;
    return 0;
}
