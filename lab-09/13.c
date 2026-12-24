// Вариант 13. Найти ФИО и ID клиентов с минимальными расходами
// за заданный промежуток времени суток.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <errno.h>

typedef struct {
    char date[9];
    int time;
    int expense;
    long long amount;
} Transaction;

typedef struct {
    int id;
    char *fio;
    size_t n;
    Transaction *tr;
    long long total;
} Client;

// Время в секундах от начала суток.
int seconds(const char *s) {
    int h, m, sec;
    char extra;
    if (sscanf(s, "%d.%d.%d%c", &h, &m, &sec, &extra)!=3 ||
        h<0 || h>23 || m<0 || m>59 || sec<0 || sec>59) {
        return -1;
    }
    return h*3600+m*60+sec;
}

// Суммы храним в копейках, чтобы сравнивать их без ошибки округления.
int money(const char *s, long long *amount) {
    char *end;
    errno=0;
    long long rub=strtoll(s, &end, 10);
    if (errno || end==s || rub<0 || s[0]=='-') {
        return 0;
    }

    int kop=0;
    if (*end=='.' || *end==',') {
        end++;
        if (*end<'0' || *end>'9') {
            return 0;
        }
        kop=(*end-'0')*10;
        end++;
        if (*end>='0' && *end<='9') {
            kop+=*end-'0';
            end++;
        }
    }

    if (*end!='\0' || rub>(LLONG_MAX-kop)/100) {
        return 0;
    }
    *amount=rub*100+kop;
    return *amount>0;
}

char *read_name(FILE *file) {
    size_t cap=64, len=0;
    char *name=malloc(cap);
    if (!name) {
        return NULL;
    }

    int ch;
    while ((ch=fgetc(file))!='\n' && ch!=EOF) {
        if (len+1==cap) {
            if (cap>SIZE_MAX/2) {
                free(name);
                return NULL;
            }
            cap*=2;
            char *p=realloc(name, cap);
            if (!p) {
                free(name);
                return NULL;
            }
            name=p;
        }
        if (ch=='\t') {
            ch=' ';
        }
        name[len++]=(char)ch;
    }
    if (len>0 && name[len-1]=='\r') {
        len--;
    }
    name[len]='\0';
    if (len==0) {
        free(name);
        return NULL;
    }
    return name;
}

int read_tr(FILE *file, Transaction *t) {
    char time[9], type[16], amount[32];
    if (fscanf(file, "%8s%8s%15s%31s", t->date, time, type, amount)!=4) {
        return 0;
    }

    t->time=seconds(time);
    if (strcmp(type, "Расход")==0) {
        t->expense=1;
    } else if (strcmp(type, "Приход")==0) {
        t->expense=0;
    } else {
        return 0;
    }
    return t->time>=0 && money(amount, &t->amount);
}

int read_client(FILE *file, Client *c) {
    c->fio=read_name(file);
    if (!c->fio || fscanf(file, "%zu", &c->n)!=1 ||
        c->n>SIZE_MAX/sizeof(Transaction)) {
        return 0;
    }

    if (c->n>0) {
        c->tr=malloc(c->n*sizeof(Transaction));
        if (!c->tr) {
            return 0;
        }
    }
    for (size_t i=0; i<c->n; i++) {
        if (!read_tr(file, &c->tr[i])) {
            return 0;
        }
    }
    return 1;
}

int load_clients(FILE *file, Client **a, size_t *n) {
    size_t cap=0;
    int id, status;
    while ((status=fscanf(file, "%d ", &id))==1) {
        if (*n==cap) {
            if (cap>SIZE_MAX/sizeof(Client)/2) {
                return 0;
            }
            cap=cap==0 ? 4 : cap*2;
            Client *p=realloc(*a, cap*sizeof(Client));
            if (!p) {
                return 0;
            }
            *a=p;
        }
        Client *c=&(*a)[*n];
        *c=(Client){0};
        c->id=id;
        (*n)++;
        if (!read_client(file, c)) {
            return 0;
        }
    }
    return status==EOF && !ferror(file);
}

void free_clients(Client *a, size_t n) {
    for (size_t i=0; i<n; i++) {
        free(a[i].fio);
        free(a[i].tr);
    }
    free(a);
}

// Учитываем обе границы периода, в том числе переход через полночь.
int in_period(int time, int from, int to) {
    if (from<=to) {
        return time>=from && time<=to;
    }
    return time>=from || time<=to;
}

int expenses(Client *a, size_t n, int from, int to) {
    for (size_t i=0; i<n; i++) {
        a[i].total=0;
        for (size_t j=0; j<a[i].n; j++) {
            Transaction t=a[i].tr[j];
            if (t.expense && in_period(t.time, from, to)) {
                if (a[i].total>LLONG_MAX-t.amount) {
                    return 0;
                }
                a[i].total+=t.amount;
            }
        }
    }
    return 1;
}

long long minimum(const Client *a, size_t n) {
    long long min=a[0].total;
    for (size_t i=1; i<n; i++) {
        if (a[i].total<min) {
            min=a[i].total;
        }
    }
    return min;
}

void print_min(const Client *a, size_t n, long long min) {
    printf("Min: %lld.%02lld\n", min/100, min%100);
    for (size_t i=0; i<n; i++) {
        if (a[i].total==min) {
            printf("%d\t%s\n", a[i].id, a[i].fio);
        }
    }
}

int main(int argc, char **argv) {
    if (argc!=2) {
        puts("Usage: 13 filename");
        return 1;
    }
    FILE *file=fopen(argv[1], "r");
    if (!file) {
        puts("Cannot open file");
        return 1;
    }

    Client *a=NULL;
    size_t n=0;
    int ok=load_clients(file, &a, &n);
    fclose(file);
    if (!ok) {
        puts("Cannot read data");
        free_clients(a, n);
        return 1;
    }

    char start[9], end[9];
    int from, to;
    if (scanf("%8s%8s", start, end)!=2 ||
        (from=seconds(start))<0 || (to=seconds(end))<0) {
        puts("Invalid time");
        free_clients(a, n);
        return 1;
    }

    if (n==0) {
        puts("No clients");
    } else if (expenses(a, n, from, to)) {
        print_min(a, n, minimum(a, n));
    } else {
        puts("Amount overflow");
        free_clients(a, n);
        return 1;
    }
    free_clients(a, n);
    return 0;
}
