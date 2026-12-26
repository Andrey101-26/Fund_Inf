// Вариант 13. Дескрипторы границ, однонаправленный список,
// сортировка по невозрастанию возраста в днях.

#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <string.h>
#include <time.h>

typedef struct {
    size_t id;
    char name[11];
    char surname[16];
    char birthday[11];
    long long age;
} Person;

typedef struct Node {
    Person person;
    struct Node *next;
} Node;

typedef struct {
    allocator_context manager;
    Node *first;
    long long today;
} List;

int leap(int y) {
    return y%4==0 && (y%100!=0 || y%400==0);
}

long long days(int d, int m, int y) {
    const int month[]={31,28,31,30,31,30,31,31,30,31,30,31};
    long long prev=y-1;
    long long n=prev*365+prev/4-prev/100+prev/400+d;
    for (int i=0; i<m-1; i++) {
        n+=month[i];
    }
    if (m>2 && leap(y)) {
        n++;
    }
    return n;
}

int read_person(FILE *file, Person *p, long long today) {
    if (fscanf(file, "%zu %10s %15s %10s",
        &p->id, p->name, p->surname, p->birthday)!=4) {
        return 0;
    }
    int d, m, y;
    if (sscanf(p->birthday, "%d.%d.%d", &d, &m, &y)!=3 ||
        y<1 || y>9999 || m<1 || m>12 || d<1 || d>31) {
        return 0;
    }
    p->age=today-days(d, m, y);
    return 1;
}

// Вставка по убыванию возраста
int add(List *l, Person p) {
    allocator_block block=NULL;
    if (allocator_malloc(l->manager, sizeof(Node), &block)) {
        return 1;
    }
    Node *node=block;
    node->person=p;

    Node *prev=NULL;
    Node *cur=l->first;
    while (cur && cur->person.age>=p.age) {
        prev=cur;
        cur=cur->next;
    }
    node->next=cur;
    if (prev) {
        prev->next=node;
    } else {
        l->first=node;
    }
    return 0;
}

void remove_id(List *l, size_t id) {
    Node *prev=NULL;
    Node *p=l->first;
    while (p) {
        Node *next=p->next;
        if (p->person.id==id) {
            if (prev) {
                prev->next=next;
            } else {
                l->first=next;
            }
            allocator_block block=p;
            allocator_free(l->manager, &block);
        } else {
            prev=p;
        }
        p=next;
    }
}

void clear(List *l) {
    while (l->first) {
        allocator_block block=l->first;
        l->first=l->first->next;
        allocator_free(l->manager, &block);
    }
}

void print_list(const List *l) {
    puts("List:");
    for (Node *p=l->first; p; p=p->next) {
        Person x=p->person;
        printf("%zu %s %s %s %lld\n",
            x.id, x.name, x.surname, x.birthday, x.age);
    }
}

void dump_block(allocator_context const manager, void const *shift,
    size_t size, allocator_block_state state) {
    (void)manager;
    printf("[0x%" PRIxPTR "|%zu] %s\n", (uintptr_t)shift, size,
        state==ALLOCATOR_BLOCK_STATE_OCCUPIED ? "occupied" : "free");
}

int prime(int n) {
    for (int i=2; i<=n/i; i++) {
        if (n%i==0) {
            return 0;
        }
    }
    return n>1;
}

void fill_primes(int *a) {
    int k=0;
    for (int n=2; k<25; n++) {
        if (prime(n)) {
            a[k++]=n;
        }
    }
}

int commands(List *l, FILE *file) {
    char cmd[10];
    while (fscanf(file, "%9s", cmd)==1) {
        if (strcmp(cmd, "add")==0) {
            Person p={0};
            if (!read_person(file, &p, l->today)) {
                return 1;
            }
            if (add(l, p)) {
                puts("Not enough memory");
                return 1;
            }
        } else if (strcmp(cmd, "remove")==0) {
            size_t id;
            if (fscanf(file, "%zu", &id)!=1) {
                return 1;
            }
            remove_id(l, id);
        } else {
            return 1;
        }
    }
    return ferror(file)!=0;
}

int parse_mode(const char *s, allocator_fit_mode *mode) {
    if (strcmp(s, "first")==0) {
        *mode=ALLOCATOR_FIT_MODE_FIRST;
    } else if (strcmp(s, "best")==0) {
        *mode=ALLOCATOR_FIT_MODE_BEST;
    } else if (strcmp(s, "worst")==0) {
        *mode=ALLOCATOR_FIT_MODE_WORST;
    } else {
        return 0;
    }
    return 1;
}

int main(int argc, char **argv) {
    if (argc!=4) {
        puts("Usage: lab12 size first|best|worst commands.txt");
        return 1;
    }

    char *end;
    errno=0;
    uintmax_t size=strtoumax(argv[1], &end, 10);
    allocator_fit_mode mode;
    if (errno || end==argv[1] || *end!='\0' || argv[1][0]=='-' ||
        size==0 || size>SIZE_MAX || !parse_mode(argv[2], &mode)) {
        puts("Invalid arguments");
        return 1;
    }
    FILE *file=fopen(argv[3], "r");
    if (!file) {
        puts("Cannot open file");
        return 1;
    }

    time_t now=time(NULL);
    struct tm *date=localtime(&now);
    if (!date) {
        fclose(file);
        return 1;
    }
    List l={NULL, NULL, days(date->tm_mday, date->tm_mon+1, date->tm_year+1900)};
    if (allocator_init(NULL, &l.manager, boundary_allocate,
        boundary_deallocate, (size_t)size, mode)) {
        puts("Cannot create manager");
        fclose(file);
        return 1;
    }

    const char text[]="It works!";
    allocator_block str=NULL, nums=NULL;
    int status=1;
    if (allocator_malloc(l.manager, sizeof(text), &str)==0 &&
        allocator_malloc(l.manager, 25*sizeof(int), &nums)==0) {
        memcpy(str, text, sizeof(text));
        fill_primes(nums);
        puts(str);
        int *a=nums;
        for (int i=0; i<25; i++) {
            printf("%d%c", a[i], i==24 ? '\n' : ' ');
        }

        status=commands(&l, file);
        if (!status) {
            print_list(&l);
            puts("Memory:");
            allocator_dump(l.manager, dump_block);
        } else {
            puts("Cannot execute commands");
        }
    } else {
        puts("Not enough memory");
    }

    clear(&l);
    if (str) {
        allocator_free(l.manager, &str);
    }
    if (nums) {
        allocator_free(l.manager, &nums);
    }

    puts("After free:");
    allocator_dump(l.manager, dump_block);
    allocator_deinit(&l.manager);
    fclose(file);
    return status;
}
