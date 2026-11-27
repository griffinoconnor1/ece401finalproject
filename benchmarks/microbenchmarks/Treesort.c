#include <stdio.h>
#include <stdlib.h>

#define SORTELEMENTS 5000

struct node {
    struct node *left, *right;
    int val;
};

long seed;
int sortlist[SORTELEMENTS + 1];

void Initrand(void) { seed = 74755L; }

int Rand(void) {
    seed = (seed * 1309L + 13849L) & 65535L;
    return (int)seed;
}

void tInitarr(void) {
    long temp;
    Initrand();
    for (int i = 1; i <= SORTELEMENTS; i++) {
        temp = Rand();
        sortlist[i] = (int)(temp - (temp / 100000L) * 100000L - 50000L);
    }
}

struct node *NewNode(int n) {
    struct node *t = (struct node *)malloc(sizeof(struct node));
    t->left = NULL;
    t->right = NULL;
    t->val = n;
    return t;
}

void Insert(int n, struct node *t) {
    if (n > t->val) {
        if (t->left == NULL) t->left = NewNode(n);
        else Insert(n, t->left);
    } else if (n < t->val) {
        if (t->right == NULL) t->right = NewNode(n);
        else Insert(n, t->right);
    }
}

int Checktree(struct node *p) {
    int result = 1;
    if (p->left != NULL) {
        if (p->left->val <= p->val) result = 0;
        else result = Checktree(p->left) && result;
    }
    if (p->right != NULL) {
        if (p->right->val >= p->val) result = 0;
        else result = Checktree(p->right) && result;
    }
    return result;
}

void Freetree(struct node *p) {
    if (!p) return;
    Freetree(p->left);
    Freetree(p->right);
    free(p);
}

int main(void) {
    int ok = 1;
    for (int iter = 0; iter < 30; iter++) {
        tInitarr();
        struct node *tree = NewNode(sortlist[1]);
        for (int i = 2; i <= SORTELEMENTS; i++)
            Insert(sortlist[i], tree);
        if (!Checktree(tree)) ok = 0;
        Freetree(tree);
    }
    printf("%d\n", ok);
    return 0;
}
