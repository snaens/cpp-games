/* Azul
 * - Trog mit 5 steintyoen je 50stk
 * - Davon 5 Buckets mit je 5 random steine
 *
 xxxxx xxxxx xxxxx xxxxx xxxxx
   ^
      x xxxxx
     xx xx  x
    xxx x x x
   xxxx x  xx
> xxxxx xxxxx
*/
#include <cstdio>
#include <stdlib.h>
#include <time.h>

using namespace std;

#define POOL_DEPTH 50
#define NUM_BUCKETS 5
#define BUCKET_DEPTH 5
const char CHIP_CHARS[5] = {'#','X','%','$','!'};


struct bucket {
  bool is_empty;
  string chips[BUCKET_DEPTH];
};

bucket buckets[NUM_BUCKETS];

enum bketprnt_mode {
  BKP_NORMAL,
  BKP_SELECT_BUCKET,
  BKP_SELECT_CHIPS
};

void print_buckets(bketprnt_mode mode, int bketsel, char chipsel) {
  // boxes around buckets + selector
  for(int i = 0; i < NUM_BUCKETS; i++)
    printf("┌─────┐ ");
  printf("\n");
  for(int i = 0; i < NUM_BUCKETS; i++) {
    printf("│");
    for(int j = 0; j < BUCKET_DEPTH; j++)
      printf("%c", buckets[i].chips[j]);
    printf("│ ");
  }

  printf("\n");
  for(int i = 0; i < NUM_BUCKETS; i++) {
    if(mode == BKP_SELECT_CHIPS && i == bketsel) {
      printf("└");
      for(int b = 0; b < BUCKET_DEPTH; b++)
        printf(buckets[bketsel].chips[b] == chipsel ? "^" : "─");
      printf("┘ ");
    } else
      printf("└─────┘ ");
  }

  printf("\n");
  if(mode != BKP_NORMAL) {
    for(int l = 0; l < bketsel; l++)
      printf("        ");
    printf("  ^^^\n");
  } else
    printf("\n");

  printf("\n");
}

void print_playerboard(char playerboard[5][10] ) {
  printf("        ┌─┐ ┌─┬─┬─┬─┬─┐\n"
         "        │%c│→│%c│%c│%c│%c│%c│\n"
         "      ┌─┼─┤ ├─┼─┼─┼─┼─┤\n"
         "      │%c│%c│→│%c│%c│%c│%c│%c│\n"
         "    ┌─┼─┼─┤ ├─┼─┼─┼─┼─┤\n"
         "    │%c│%c│%c│→│%c│%c│%c│%c│%c│\n"
         "  ┌─┼─┼─┼─┤ ├─┼─┼─┼─┼─┤\n"
         "  │%c│%c│%c│%c│→│%c│%c│%c│%c│%c│\n"
         "┌─┼─┼─┼─┼─┤ ├─┼─┼─┼─┼─┤\n"
         "│%c│%c│%c│%c│%c│→│%c│%c│%c│%c│%c│\n"
         "└─┴─┴─┴─┴─┘ └─┴─┴─┴─┴─┘\n",
                                                                                 playerboard[0][4], playerboard[0][5],playerboard[0][6],playerboard[0][7],playerboard[0][8],playerboard[0][9],
                                                               playerboard[1][3],playerboard[1][4], playerboard[1][5],playerboard[1][6],playerboard[1][7],playerboard[1][8],playerboard[1][9],
                                             playerboard[2][2],playerboard[2][3],playerboard[2][4], playerboard[2][5],playerboard[2][6],playerboard[2][7],playerboard[2][8],playerboard[2][9],
                           playerboard[3][1],playerboard[3][2],playerboard[3][3],playerboard[3][4], playerboard[3][5],playerboard[3][6],playerboard[3][7],playerboard[3][8],playerboard[3][9],
         playerboard[4][4],playerboard[4][1],playerboard[4][2],playerboard[4][3],playerboard[4][4], playerboard[4][5],playerboard[4][6],playerboard[4][7],playerboard[4][8],playerboard[4][9]);
}

// randomly fill buckets from pool
void fill_buckets() {
  
}

int main() {
  for(int i = 0; i < NUM_BUCKETS; i++)
    for(int j = 0; j < BUCKET_DEPTH; j++)
      buckets[i].chips[j] = CHIP_CHARS[0];

  printf("How many Players? ");
  int player_count = 0;
  scanf("%d", &player_count);

  char board[player_count][5][10];
  for(int i = 0; i < player_count; i++)
    for(int j = 0; j < 5; j++)
      for(int k = 0; k < 10; k++)
        if(k < 5)
          board[i][j][k] = ' ';
        else
          board[i][j][k] = CHIP_CHARS[(j+k) % 5];

  while(getchar() != '\n')
  ;

  // das Spiel beginnt!
//  for(int player = 1; player <= player_count; player++) {
    // bucket stage
    int bketsel = 2;
    char c = 0;
    do {
      print_buckets(BKP_SELECT_BUCKET, bketsel, 1);
      c = getchar();
    } while(c != '\n');
    do {
      print_buckets(BKP_SELECT_CHIPS, bketsel, '#');
      c = getchar();
    } while(c != '\n');
    print_playerboard(board[0]);
    
//  }
}
