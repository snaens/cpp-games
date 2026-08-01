#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
  printf("Wie viele Würfel? ");
  int n = 0;
  scanf("%d", &n);

  while (getchar() != '\n')
    ;
  srand(time(NULL));

  while (getchar() == '\n')
    for (int i = 1; i <= n; i++)
      printf(" Würfel %d: %d\n", i, rand() % 6 + 1);
}
