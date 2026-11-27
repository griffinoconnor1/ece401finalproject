#include <stdio.h>

#define SORTELEMENTS 5000

long seed;
int sortlist[SORTELEMENTS + 1];
int biggest, littlest;

void Initrand(void) { seed = 74755L; }

int Rand(void) {
    seed = (seed * 1309L + 13849L) & 65535L;
    return (int)seed;
}

void Initarr(void) {
    int i;
    long temp;
    Initrand();
    biggest = 0;
    littlest = 0;
    for (i = 1; i <= SORTELEMENTS; i++) {
        temp = Rand();
        sortlist[i] = (int)(temp - (temp / 100000L) * 100000L - 50000L);
        if (sortlist[i] > biggest) biggest = sortlist[i];
        else if (sortlist[i] < littlest) littlest = sortlist[i];
    }
}

void Quicksort(int a[], int l, int r) {
    int i = l, j = r;
    int x = a[(l + r) / 2];
    int w;
    do {
        while (a[i] < x) i++;
        while (x < a[j]) j--;
        if (i <= j) {
            w = a[i];
            a[i] = a[j];
            a[j] = w;
            i++;
            j--;
        }
    } while (i <= j);
    if (l < j) Quicksort(a, l, j);
    if (i < r) Quicksort(a, i, r);
}

int main(void) {
    for (int iter = 0; iter < 100; iter++) {
        Initarr();
        Quicksort(sortlist, 1, SORTELEMENTS);
        if ((sortlist[1] != littlest) || (sortlist[SORTELEMENTS] != biggest))
            printf("Error in Quicksort.\n");
    }
    printf("%d\n", sortlist[1]);
    return 0;
}
