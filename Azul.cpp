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

/* TODO:
 * only redraw what changed, not whole screen (performamce)
 * clock changes by time, not keyboard input
 */
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <ncurses.h>
#include <string>
#include <unistd.h>
#include <vector>

using namespace std;

#define NUM_BUCKETS 5
#define BUCKET_DEPTH 5
const string CHIP_CHARS[6] = {"  ", "()", "∇Δ", "≪≫", "::", "⟨⟩"};
typedef int Chip;

// player action states
enum state {
  STATE_BUCKETSEL,
  STATE_CHIPSEL,
  STATE_CHIPSHIFT,
  STATE_TURNDONE,
}
state = STATE_BUCKETSEL;


// buckets to select chips from
struct bucket {
  bool is_empty = true;
  Chip chips[BUCKET_DEPTH]{};
};
bucket buckets[NUM_BUCKETS];

// leftover chips from bucket selection land in the pool
// (which essentially acts as another bucket)
vector<Chip> pool;

// player boards
// chipfield is a 5x5 matrix, using all tiles in a striped pattern, fields of which are filled whenever a shiftfield fills
// shiftfields have lengths in a gradient pattern from 1..5 and may only contain one tile type
// for brevity shiftfields are inplemented with via "token * n_amount" (encoded as pair)
struct chip_cache {
  Chip chip;
  unsigned int amount;
};

struct playerboard {
  chip_cache chip_buffer;
  chip_cache shiftfield[5];
  Chip chipfield[5][5]{};
};
vector<playerboard> playerboards;

bool redraw_all = true;

// Source - https://stackoverflow.com/a/707426
// Posted by Lara Bailey, modified by community. See post 'Timeline' for change
// history Retrieved 2026-08-05, License - CC BY-SA 2.5
int wrap(int kX, int const kLowerBound, int const kUpperBound) {
  int range_size = kUpperBound - kLowerBound + 1;

  if (kX < kLowerBound)
    kX += range_size * ((kLowerBound - kX) / range_size + 1);

  return kLowerBound + (kX - kLowerBound) % range_size;
}

//  ┌──────────┐  ┌────...
//  │1122334455│  │1122...
//  └──────────┘  └────...
//    ←^^^^^^→
void draw_buckets(int bketsel, int chipsel = 0) {
  int yoffset = 1, xoffset = 2;
  // buckets are 12 chars long, chips are 2 chars wide
  const int BUCKET_WIDTH = 2*BUCKET_DEPTH + 2;
  // 2 chars spacing between buckets
  const int BUCKET_SPACING_X = 2;
  const int BUCKET_SPACING_Y = 1;
  const int BUCKET_HEIGHT = 3;

  const int buckets_per_line = floor(getmaxx(stdscr) / (BUCKET_WIDTH + BUCKET_SPACING_X));
  string hbar;
  string hblank = "  ";
  for (int i = 0; i < BUCKET_DEPTH; i++) {
    hbar   += "──";
    hblank += "  ";
  }

  // boxes around buckets + selector
  for (int i = 0, x = 0, y = 0; i < NUM_BUCKETS; i++) {
    // spacing: width + 2 tiles spacing
    x = (BUCKET_WIDTH + BUCKET_SPACING_X) * wrap(i, 0, buckets_per_line - 1);
    y = (BUCKET_HEIGHT + BUCKET_SPACING_Y) * floor(i / buckets_per_line);

    // draw boxes
    mvprintw(y + yoffset    , x + xoffset, "%s", ("┌" + hbar + "┐").c_str());
    mvaddstr(y + yoffset + 1, x + xoffset                   , "│");
    mvaddstr(y + yoffset + 1, x + xoffset + BUCKET_WIDTH - 1, "│");
    mvprintw(y + yoffset + 2, x + xoffset, "%s", ("└" + hbar + "┘").c_str());

    for (int j = 0; j < BUCKET_DEPTH; j++) {
      if (!buckets[i].is_empty) {
        attron(COLOR_PAIR(buckets[i].chips[j] + 1));
        mvprintw(y + yoffset + 1, xoffset + 1 + (2 * j) + x, "%s",
                 CHIP_CHARS[buckets[i].chips[j]].c_str());
        attroff(COLOR_PAIR(buckets[i].chips[j] + 1));
      }

      if (state == STATE_CHIPSEL && !buckets[i].is_empty &&
          buckets[i].chips[j] == buckets[i].chips[chipsel] && bketsel == i) {
        if (j == chipsel) { // highlight pointer
          attron(COLOR_PAIR(7));
          mvaddstr(y + yoffset + 2, xoffset + 1 + (2 * j) + x, "^^");
          attroff(COLOR_PAIR(7));
        } else
          mvaddstr(y + yoffset + 2, xoffset + 1 + (2 * j) + x, "^^");
      }
    }
    if (state == STATE_BUCKETSEL && bketsel == i) {
      attron(COLOR_PAIR(7));
      mvaddstr(y + yoffset + 3, xoffset + x, "  ←^^^^^^→");
      attroff(COLOR_PAIR(7));
    }
    else if (state == STATE_CHIPSEL && bketsel == i)
      mvaddstr(y + yoffset + 3, xoffset + x, "   ^^^^^^ ");
    else
      // clear space where arrow pointer goes
//      mvprintw(y + yoffset + 3, x + xoffset, "%s", hblank.c_str());
      mvaddstr(y + yoffset + 3, xoffset + x, hblank.c_str());
  }
}

//  ⁰↓
//   ╭──╮        ┌──┐ ┌──┬──┬──┬──┬──┐
//   │xx│x2      │xx│→│11│22│33│44│55│
//   ╰──╯     ┌──┼──┤ ├──┼──┼──┼──┼──┤
//            │xx│xx│→│55│11│22│33│44│
//         ┌──┼──┼──┤ ├──┼──┼──┼──┼──┤
//         │xx│xx│xx│→│44│55│11│22│33│
//      ┌──┼──┼──┼──┤ ├──┼──┼──┼──┼──┤
//      │xx│xx│xx│xx│→│33│44│55│11│22│
//   ┌──┼──┼──┼──┼──┤ ├──┼──┼──┼──┼──┤
// >>│xx│xx│xx│xx│xx│→│22│33│44│55│11│
//   └──┴──┴──┴──┴──┘ └──┴──┴──┴──┴──┘
void draw_playerboard(int index, int select = -1) {
  int yoffset = 11, xoffset = 2;
  // board: 16c wide, 11c high

  // buffer
  if (state == STATE_CHIPSHIFT) {
    attron(COLOR_PAIR(7));
    mvprintw(yoffset + 0, xoffset, "╭──╮");
    mvprintw(yoffset + 1, xoffset, "│  │x");
    mvprintw(yoffset + 2, xoffset, "╰──╯");
    mvprintw(yoffset + 1, xoffset + 5, "%c", '0' + (playerboards[index].chip_buffer.amount));
    attroff(COLOR_PAIR(7));
    attron(COLOR_PAIR(playerboards[index].chip_buffer.chip + 1));
    mvprintw(yoffset + 1, xoffset + 1, "%s", CHIP_CHARS[playerboards[index].chip_buffer.chip].c_str());
    attroff(COLOR_PAIR(playerboards[index].chip_buffer.chip + 1));
  }

  // shift triangle
  for (int i = 0; i < 5; i++) // 5 shift rows
    for (int j = 0; j <= i; j++) { // i shift columns
      // shiftfield data columns
      if (j == 0)
        mvprintw(yoffset + (2 * i), xoffset + 13 - (3 * j),
                 (i == 0) ? "──┐" : "──┤");
      else
        mvprintw(yoffset + (2 * i), xoffset + 13 - (3 * j), "──┼");
      if (select == i) {
        attron(COLOR_PAIR(7));
        mvprintw(yoffset + 1 + (2 * i), xoffset + 10 - (3 * j), ">>");
        attroff(COLOR_PAIR(7));
      }
      mvprintw(yoffset + (2 * i), xoffset + 12 - (3 * j), "┌");
      mvprintw(yoffset + 1 + (2 * i), xoffset + 12 - (3 * j), "│  │");
      if (playerboards[index].shiftfield[i].amount > j) {
        attron(COLOR_PAIR(playerboards[index].shiftfield[i].chip + 1));
        mvprintw(yoffset + 1 + (2 * i), xoffset + 13 - (3 * j), "%s",
                 CHIP_CHARS[playerboards[index].shiftfield[i].chip].c_str());
        attroff(COLOR_PAIR(playerboards[index].shiftfield[i].chip + 1));
      }
    }
  // lazy fix
  mvprintw(yoffset + 10, xoffset, "└──┴──┴──┴──┴──┘");

  // board
  for (int i = 0; i < 5; i++) // 5 data rows
    mvprintw(yoffset + 1 + (2 * i), xoffset + 16, "→");

  for (int i = 0; i < 5; i++) { // 5 data rows
    if (i != 0)
      mvprintw(yoffset + (2 * i), xoffset + 17, "├──┼──┼──┼──┼──┤");
    for (int j = 0; j < 5; j++) {
      // chipfield data columns
      mvprintw(yoffset + 1 + (2 * i), xoffset + 17 + (3 * j), "│  │");

      // fill board with background pattern
      attron(A_DIM);
      mvprintw(yoffset + 1 + (2 * i), xoffset + 18 + (3 * j), "%s",
               CHIP_CHARS[wrap(i + j, 0, 4) + 1].c_str());
      attroff(A_DIM);

      // fill board with data
      if (playerboards[index].chipfield[i][j] > 0) {
        attron(COLOR_PAIR(playerboards[index].chipfield[i][j] + 1));
        mvprintw(yoffset + 1 + (2 * i), xoffset + 18 + (3 * j), "%s",
                 CHIP_CHARS[playerboards[index].chipfield[i][j]].c_str());
        attroff(COLOR_PAIR(playerboards[index].chipfield[i][j] + 1));
      }
    }
  }
  mvprintw(yoffset, xoffset + 17, "┌──┬──┬──┬──┬──┐");
  mvprintw(yoffset + 10, xoffset + 17, "└──┴──┴──┴──┴──┘");
}

// randomly fill buckets from pool
void fill_buckets() {}

void draw_bar(int players, int player_now = -1) {
  attron(COLOR_PAIR(1));
  string text = to_string(players) + " Players";
  if (player_now != -1)
    text.append(" || Curr Player " + to_string(player_now));
  string str(getmaxx(stdscr) - text.length(), ' ');

  str.insert((getmaxx(stdscr) - text.length()) / 2, text);
  mvprintw(0, 0, str.c_str(), players);
  attroff(COLOR_PAIR(1));
}

void draw_helpbar(enum state gamestate) {
  // Entries of help bar, contain hotkey and description
  const int entry_maxlen = 17;
  const int hotkey_maxlen = 1;
  const int text_maxlen = entry_maxlen - (hotkey_maxlen + 2);
  // eg.: q quit          ↑ up            ↓ down
  // +2: spacing between elements + between hotkey & text

  typedef std::pair<string, string> Entry;
  std::vector<Entry> entries;

  entries.push_back(Entry("q", "Quit"));
  switch (gamestate) {
    case STATE_BUCKETSEL:
      entries.push_back(Entry("←", "Move left"));
      entries.push_back(Entry("→", "Move right"));
      entries.push_back(Entry("↑", "Select bucket"));
      break;
    case STATE_CHIPSEL:
      entries.push_back(Entry("←", "Move left"));
      entries.push_back(Entry("→", "Move right"));
      entries.push_back(Entry("↓", "Unselect bucket"));
      entries.push_back(Entry("␣", "Select chips"));
      break;
    case STATE_CHIPSHIFT:
      entries.push_back(Entry("↑", "Move up"));
      entries.push_back(Entry("↓", "Move down"));
      entries.push_back(Entry("␣", "Shift chip in"));
      break;
    case STATE_TURNDONE:
      entries.push_back(Entry("n", "Next player"));
      break;
  }

  // how many Entries fit in a line (fixed entry length) [floor'd, wrap at this value]
  unsigned int max_entries_per_line = std::floor(getmaxx(stdscr) / entry_maxlen);
  // how many lines will we need for x entries at n entries/line + 1 spacer line [ceil'd, offset height by this]
  unsigned int start_y = getmaxy(stdscr) - (std::ceil(entries.size() / max_entries_per_line) + 1);
  unsigned int y = start_y, ntry_ctr = 0, x = 0;
  for (auto entry: entries) {
    // increment rows
    if (ntry_ctr >= max_entries_per_line) {
      y++;
      ntry_ctr = 0;
      x = 0;
    }
    // inverted - print hotkey
    attron(COLOR_PAIR(1));
    mvprintw(y, x, entry.first.c_str(), stdscr);
    attroff(COLOR_PAIR(1));
    x += hotkey_maxlen + 1;
    // regular - print description
    mvprintw(y, x, entry.second.c_str(), stdscr);
    x += text_maxlen + 1;
    ntry_ctr++;
  }
}

void reset_graphics() {
  redraw_all = true;
}

int main() {
  int player_count = 0;
  while (player_count < 2) {
    printf("How many Players? ");
    scanf("%d", &player_count);
  }
  srand(time(nullptr));

  setlocale(LC_ALL, ""); // fixes box chars
  initscr();
  raw();
  // cbreak();
  keypad(stdscr, TRUE);
  noecho();
  curs_set(0);
  start_color();

  init_pair(1, COLOR_BLACK, COLOR_WHITE);   // inverted
  init_pair(2, COLOR_BLACK, COLOR_GREEN);   // tile 1
  init_pair(3, COLOR_WHITE, COLOR_RED);     // tile 2
  init_pair(4, COLOR_BLACK, COLOR_YELLOW);  // tile 3
  init_pair(5, COLOR_WHITE, COLOR_MAGENTA); // tile 4
  init_pair(6, COLOR_WHITE, COLOR_CYAN);    // tile 5
  init_pair(7, COLOR_YELLOW, COLOR_BLACK);  // highlighter

  // init graphics
  reset_graphics();

  // init game data
  for (auto &bucket : buckets) {
    for (auto &chip : bucket.chips)
      chip = rand() % 5 + 1;
    bucket.is_empty = false;
  }

  for (int i = 0; i < player_count; i++) {
    playerboard pb;
    for (int j = 0; j < 5; j++) {
      pb.shiftfield[j].chip = 0;
      pb.shiftfield[j].amount = 0;
      for (int k = 0; k < 5; k++)
        pb.chipfield[j][k] = 0;
    }
    playerboards.push_back(pb);
  }

  // begin game!
  int bucketsel = 2, chipsel = 2, shiftsel = 2;
statemachine:
  int c = 0;
  int lastmaxx = getmaxx(stdscr), lastmaxy = getmaxy(stdscr);
  do {
  // if the terminal is resized, ncurses stretches to match
  // this however stretches windows, thus distortig the wimdow box
  if (getmaxx(stdscr) != lastmaxx || getmaxy(stdscr) != lastmaxy)
    reset_graphics();
  refresh();
//  usleep(50000);
  draw_helpbar(state);
  draw_bar(player_count);
  switch (state) {
    case STATE_BUCKETSEL:
      if (c == KEY_LEFT)
        bucketsel--;
      if (c == KEY_RIGHT)
        bucketsel++;
      if (c == '\n' || c == ' ' || c == KEY_UP) {
        state = STATE_CHIPSEL;
        goto statemachine;
      }
      bucketsel = wrap(bucketsel, 0, 4);
      draw_buckets(bucketsel);
      draw_playerboard(0);
      break;
    case STATE_CHIPSEL:
      if (c == KEY_LEFT)
        chipsel--;
      if (c == KEY_RIGHT)
        chipsel++;
      if (c == KEY_DOWN || c == KEY_BACKSPACE) {
        state = STATE_BUCKETSEL;
        goto statemachine;
      }
      if (c == '\n' || c == ' ') {
        // carry selected chips to buffer
        // all others copy to pool
        // then clear bucket
        unsigned int counter = 0;
        for (Chip chip: buckets[bucketsel].chips)
          if (chip == buckets[bucketsel].chips[chipsel])
            counter++;
          else
            pool.push_back(chip);
        playerboards[0].chip_buffer = {buckets[bucketsel].chips[chipsel], counter};
        buckets[bucketsel].is_empty = true;
//        std::fill(buckets[bucketsel].chips, buckets[bucketsel].chips + BUCKET_DEPTH, 0);
        state = STATE_CHIPSHIFT;
        goto statemachine;
      }
      chipsel = wrap(chipsel, 0, 4);
      draw_buckets(bucketsel, chipsel);
      draw_playerboard(0);
      break;
    case STATE_CHIPSHIFT:
      if (c == KEY_UP)
        shiftsel--;
      if (c == KEY_DOWN)
        shiftsel++;
      if (c == ' ') {
          playerboards[0].shiftfield[shiftsel].chip = playerboards[0].chip_buffer.chip;
          playerboards[0].shiftfield[shiftsel].amount++;
          playerboards[0].chip_buffer.amount--;
      }
      if (playerboards[0].chip_buffer.amount == 0) {
        state = STATE_TURNDONE;
        goto statemachine;
      }


      shiftsel = wrap(shiftsel, 0, 4);
      draw_buckets(bucketsel, chipsel);
      draw_playerboard(0, shiftsel);
      break;
    case STATE_TURNDONE:
      bucketsel = 2;
      chipsel = 2;
      shiftsel = 2;
      draw_buckets(bucketsel, chipsel);
      draw_playerboard(0);
      break;
    }
    c = getch();
    clear();

  } while (c != 'q');

  // quit
  endwin();
}
