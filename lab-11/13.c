// Вариант 13. Однонаправленный кольцевой список в динамической памяти.
// Ключ int, значение char.

#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    int key;
    char value;
    struct Node *next;
} Node;

typedef struct {
    Node *last;
} List;

List create(void) {
    List l={NULL};
    return l;
}

int empty(const List *l) {
    return l->last==NULL;
}

Node *new_node(int key, char value) {
    Node *p=malloc(sizeof(Node));
    if (p) {
        p->key=key;
        p->value=value;
        p->next=p;
    }
    return p;
}

int add(List *l, int key, char value) {
    Node *p=new_node(key, value);
    if (!p) {
        return 0;
    }
    if (!empty(l)) {
        p->next=l->last->next;
        l->last->next=p;
    }
    l->last=p;
    return 1;
}

// Удаление первого элемента с заданным ключом.
int erase(List *l, int key) {
    if (empty(l)) {
        return 0;
    }
    Node *prev=l->last;
    Node *p=prev->next;
    do {
        if (p->key==key) {
            if (p==prev) {
                l->last=NULL;
            } else {
                prev->next=p->next;
                if (p==l->last) {
                    l->last=prev;
                }
            }
            free(p);
            return 1;
        }
        prev=p;
        p=p->next;
    } while (p!=l->last->next);
    return 0;
}

void clear(List *l) {
    while (!empty(l)) {
        erase(l, l->last->next->key);
    }
}

size_t count(const List *l) {
    if (empty(l)) {
        return 0;
    }
    size_t n=0;
    Node *p=l->last->next;
    do {
        n++;
        p=p->next;
    } while (p!=l->last->next);
    return n;
}

Node *find(const List *l, int key) {
    if (empty(l)) {
        return NULL;
    }
    Node *p=l->last->next;
    do {
        if (p->key==key) {
            return p;
        }
        p=p->next;
    } while (p!=l->last->next);
    return NULL;
}

void print(const List *l) {
    if (empty(l)) {
        puts("Empty");
        return;
    }
    Node *p=l->last->next;
    do {
        printf("%d: %c\n", p->key, p->value);
        p=p->next;
    } while (p!=l->last->next);
}

void structure(const List *l) {
    printf("last=%p\n", (void *)l->last);
    if (empty(l)) {
        puts("Empty");
        return;
    }
    Node *p=l->last->next;
    do {
        printf("%p | %d %c | next=%p\n",
               (void *)p, p->key, p->value, (void *)p->next);
        p=p->next;
    } while (p!=l->last->next);
}

int sorted(const List *l) {
    if (empty(l)) {
        return 1;
    }
    for (Node *p=l->last->next; p!=l->last; p=p->next) {
        if (p->key>p->next->key) {
            return 0;
        }
    }
    return 1;
}

// Пузырьковая сортировка по ключу, последнюю пару через границу кольца не сравниваем.
void sort(List *l) {
    if (empty(l)) {
        return;
    }
    int changed;
    do {
        changed=0;
        for (Node *p=l->last->next; p!=l->last; p=p->next) {
            Node *q=p->next;
            if (p->key>q->key) {
                int key=p->key;
                char value=p->value;
                p->key=q->key;
                p->value=q->value;
                q->key=key;
                q->value=value;
                changed=1;
            }
        }
    } while (changed);
}

int insert(List *l, int key, char value) {
    if (!sorted(l)) {
        return -1;
    }
    if (empty(l) || key>=l->last->key) {
        return add(l, key, value);
    }
    Node *p=new_node(key, value);
    if (!p) {
        return 0;
    }

    Node *prev=l->last;
    while (prev->next->key<=key) {
        prev=prev->next;
    }
    p->next=prev->next;
    prev->next=p;
    return 1;
}

void menu(void) {
    puts("1 - Create empty list");
    puts("2 - Add");
    puts("3 - Delete by key");
    puts("4 - Check empty");
    puts("5 - Count");
    puts("6 - Print links");
    puts("7 - Print elements");
    puts("8 - Sort");
    puts("9 - Insert in sorted list");
    puts("10 - Find by key");
    puts("0 - Exit");
}

void skip_line(void) {
    int c;
    while ((c=getchar())!='\n' && c!=EOF) {
    }
}

int main(void) {
    List l=create();
    int cmd, key, result, status;
    char value;
    menu();

    while (1) {
        printf("> ");
        status=scanf("%d", &cmd);
        if (status==EOF || (status==1 && cmd==0)) {
            break;
        }
        if (status!=1) {
            puts("Invalid command");
            skip_line();
            continue;
        }

        switch (cmd) {
            case 1:
                clear(&l);
                l=create();
                puts("Created");
                break;
            case 2:
            case 9:
                puts("Key and value:");
                if (scanf("%d %c", &key, &value)!=2) {
                    puts("Invalid input");
                    skip_line();
                    break;
                }
                result=cmd==2 ? add(&l, key, value) : insert(&l, key, value);
                if (result==-1) {
                    puts("Sort list first");
                } else {
                    puts(result ? "Added" : "No memory");
                }
                break;
            case 3:
            case 10:
                puts("Key:");
                if (scanf("%d", &key)!=1) {
                    puts("Invalid input");
                    skip_line();
                    break;
                }
                if (cmd==3) {
                    puts(erase(&l, key) ? "Deleted" : "Not found");
                } else {
                    Node *p=find(&l, key);
                    if (p) {
                        printf("%c\n", p->value);
                    } else {
                        puts("Not found");
                    }
                }
                break;
            case 4:
                puts(empty(&l) ? "Empty" : "Not empty");
                break;
            case 5:
                printf("%zu\n", count(&l));
                break;
            case 6:
                structure(&l);
                break;
            case 7:
                print(&l);
                break;
            case 8:
                sort(&l);
                puts("Sorted");
                break;
            default:
                puts("Invalid command");
        }
    }
    clear(&l);
    return 0;
}
