#include <stdio.h>

void Try(int i, int *q, int a[], int b[], int c[], int x[]) {
    int j = 0;
    *q = 0;
    while ((!*q) && (j != 8)) {
        j = j + 1;
        *q = 0;
        if (b[j] && a[i + j] && c[i - j + 7]) {
            x[i] = j;
            b[j] = 0;
            a[i + j] = 0;
            c[i - j + 7] = 0;
            if (i < 8) {
                Try(i + 1, q, a, b, c, x);
                if (!*q) {
                    b[j] = 1;
                    a[i + j] = 1;
                    c[i - j + 7] = 1;
                }
            } else {
                *q = 1;
            }
        }
    }
}

int Doit(void) {
    int i, q;
    int a[17], b[9], c[15], x[9];
    for (i = 0; i < 9; i++) b[i] = 1;
    for (i = 0; i < 17; i++) a[i] = 1;
    for (i = 0; i < 15; i++) c[i] = 1;
    Try(1, &q, a, b, c, x);
    return q ? x[1] : -1;
}

int main(void) {
    volatile int acc = 0;
    for (int outer = 0; outer < 100; outer++) {
        for (int inner = 0; inner < 50; inner++) {
            acc += Doit();
        }
    }
    printf("%d\n", acc);
    return 0;
}
