#include "allocator.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t blocks, free_size, occupied;

static void inspect(allocator_context const m, void const *shift,
    size_t size, allocator_block_state state) {
    (void)m;
    if (blocks==0) {
        assert((uintptr_t)shift==0);
    }
    blocks++;
    if (state==ALLOCATOR_BLOCK_STATE_OCCUPIED) {
        occupied++;
    } else {
        free_size+=size;
    }
}

static void check_empty(allocator_context m, size_t size) {
    blocks=0;
    free_size=0;
    occupied=0;
    assert(allocator_dump(m, inspect)==0);
    assert(blocks==1 && occupied==0 && free_size==size);
}

static int calls_alloc, calls_free;

static void *count_allocate(void *m, size_t size) {
    calls_alloc++;
    return boundary_allocate(m, size);
}

static void count_deallocate(void *m, void *p) {
    calls_free++;
    boundary_deallocate(m, p);
}

static void test_fit(allocator_fit_mode mode) {
    allocator_context m=NULL;
    assert(allocator_init(NULL, &m, boundary_allocate, boundary_deallocate, 1024, ALLOCATOR_FIT_MODE_FIRST)==0);
    allocator_block a=NULL, b=NULL, c=NULL, d=NULL, p=NULL;
    assert(allocator_malloc(m, 128, &a)==0);
    assert(allocator_malloc(m, 16, &b)==0);
    assert(allocator_malloc(m, 64, &c)==0);
    assert(allocator_malloc(m, 16, &d)==0);

    allocator_block first=a, best=c;
    assert(allocator_free(m, &a)==0);
    assert(allocator_free(m, &c)==0);
    assert(allocator_set_fit_mode(m, mode)==0);
    assert(allocator_malloc(m, 32, &p)==0);
    if (mode==ALLOCATOR_FIT_MODE_FIRST) {
        assert(p==first);
    } else if (mode==ALLOCATOR_FIT_MODE_BEST) {
        assert(p==best);
    } else {
        assert(p!=first && p!=best);
    }
    assert(allocator_free(m, &p)==0);
    assert(allocator_free(m, &b)==0);
    assert(allocator_free(m, &d)==0);
    check_empty(m, 1024);
    assert(allocator_deinit(&m)==0 && m==NULL);
}

static void test_random(allocator_fit_mode mode) {
    allocator_context m=NULL;
    assert(allocator_init(NULL, &m, boundary_allocate,
        boundary_deallocate, 4096, mode)==0);
    allocator_block p[100]={0};
    size_t sizes[100]={0};
    srand(13);

    for (int step=0; step<10000; step++) {
        int i=rand()%100;
        if (p[i]) {
            for (size_t j=0; j<sizes[i]; j++) {
                assert(((unsigned char *)p[i])[j]==(unsigned char)i);
            }
            assert(allocator_free(m, &p[i])==0);
        } else {
            sizes[i]=8+rand()%60;
            if (allocator_malloc(m, sizes[i], &p[i])==0) {
                assert((uintptr_t)p[i]%_Alignof(max_align_t)==0);
                memset(p[i], i, sizes[i]);
            }
        }
    }

    for (int i=0; i<100; i++) {
        if (p[i]) {
            for (size_t j=0; j<sizes[i]; j++) {
                assert(((unsigned char *)p[i])[j]==(unsigned char)i);
            }
            assert(allocator_free(m, &p[i])==0);
        }
    }
    check_empty(m, 4096);
    assert(allocator_deinit(&m)==0);
}

int main(void) {
    test_fit(ALLOCATOR_FIT_MODE_FIRST);
    test_fit(ALLOCATOR_FIT_MODE_BEST);
    test_fit(ALLOCATOR_FIT_MODE_WORST);
    test_random(ALLOCATOR_FIT_MODE_FIRST);
    test_random(ALLOCATOR_FIT_MODE_BEST);
    test_random(ALLOCATOR_FIT_MODE_WORST);

    allocator_context m=NULL, other=NULL, child=NULL;
    assert(allocator_init(NULL, &m, count_allocate, count_deallocate, 4097, ALLOCATOR_FIT_MODE_FIRST)==0);
    assert(allocator_init(NULL, &other, boundary_allocate, boundary_deallocate, 101, ALLOCATOR_FIT_MODE_BEST)==0);

    allocator_block a=NULL, b=NULL, c=NULL;
    assert(allocator_malloc(m, 33, &a)==0);
    assert(allocator_malloc(m, 65, &b)==0);
    assert(allocator_malloc(m, 7, &c)==0);
    assert((uintptr_t)a%_Alignof(max_align_t)==0);
    assert((uintptr_t)b%_Alignof(max_align_t)==0);
    assert((uintptr_t)c%_Alignof(max_align_t)==0);

    memset(b, 23, 65);
    assert(allocator_free(other, &b)!=0 && b!=NULL);
    allocator_block inside=(unsigned char *)b+1;
    assert(allocator_free(m, &inside)!=0);
    for (int i=0; i<65; i++) {
        assert(((unsigned char *)b)[i]==23);
    }

    assert(allocator_free(m, &a)==0);
    assert(allocator_free(m, &c)==0);
    allocator_block old=b;
    assert(allocator_free(m, &b)==0);
    assert(allocator_free(m, &old)!=0);
    check_empty(m, 4097);

    assert(allocator_malloc(other, 101, &a)==0);
    assert(allocator_malloc(other, 1, &b)!=0);
    assert(allocator_free(other, &a)==0);
    check_empty(other, 101);
    assert(allocator_deinit(&other)==0);

    calls_alloc=0;
    calls_free=0;
    assert(allocator_init(m, &child, boundary_allocate, boundary_deallocate, 801,
        ALLOCATOR_FIT_MODE_WORST)==0);
    assert(calls_alloc==1);
    assert(allocator_malloc(child, 600, &a)==0);
    assert(calls_alloc==1);
    assert(allocator_free(m, &a)!=0);
    assert(allocator_free(child, &a)==0);
    check_empty(child, 801);
    assert(calls_free==0);
    assert(allocator_deinit(&child)==0);
    assert(calls_free==1);
    check_empty(m, 4097);
    assert(allocator_deinit(&m)==0);
    puts("OK");
    return 0;
}
