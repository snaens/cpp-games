#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>
#include <ncurses.h>
#include <string>
#include <unistd.h>
#include <vector>

using namespace std;

// CONSTANTS
#define BOARD_HEIGHT 30
#define BOARD_WIDTH 30
const string cursor = "Δ";

// DATA(-TYPES)
enum state {
  STATE_WELCOME,
  STATE_FLY
}
state = STATE_WELCOME;

struct gameboard {
  unsigned int x_coord;
  unsigned int y_coord;
};
gameboard board;

WINDOW *board_win;
WINDOW *debug_win;

// Source - https://stackoverflow.com/a/707426
// Posted by Lara Bailey, modified by community. See post 'Timeline' for change
// history Retrieved 2026-08-05, License - CC BY-SA 2.5
int wrap(int kX, int const kLowerBound, int const kUpperBound) {
  int range_size = kUpperBound - kLowerBound + 1;

  if (kX < kLowerBound)
    kX += range_size * ((kLowerBound - kX) / range_size + 1);

  return kLowerBound + (kX - kLowerBound) % range_size;
}


void draw_welcome_screen() {
    string msg = "WELCOME!";
	mvprintw(getmaxy(stdscr)/2, (getmaxx(stdscr) - msg.length())/2, "%s", msg.c_str());
}

void draw_gameboard() {
  werase(board_win);
  box(board_win, 0, 0);
  // +1 due to border
  mvwprintw(board_win, board.y_coord + 1, board.x_coord + 1, "%s", cursor.c_str());
  wrefresh(board_win);
}


void draw_debug(char ch) {
  werase(debug_win);
  box(debug_win, 0, 0);
  mvwprintw(debug_win, 1, 1, "==DEBUG==");
  mvwprintw(debug_win, 2, 1, "x: %d", board.x_coord);
  mvwprintw(debug_win, 3, 1, "y: %d", board.y_coord);
  mvwprintw(debug_win, 4, 1, "x(win): %d", board.x_coord + 1);
  mvwprintw(debug_win, 5, 1, "y(win): %d", board.y_coord + 1);
  mvwprintw(debug_win, 7, 1, "char in: %c", ch);
  wrefresh(debug_win);
}

void draw_topbar() {
  string text = "Ncurses game input demo";
  string bar(getmaxx(stdscr) - text.length(), ' ');
  bar.insert((getmaxx(stdscr) - text.length()) / 2, text);

  attron(COLOR_PAIR(1));
  mvprintw(0, 0, "%s", bar.c_str());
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
    case STATE_WELCOME:
      entries.push_back(Entry("␣", "Begin game!"));
      break;
    case STATE_FLY:
      entries.push_back(Entry("←", "Move left"));
      entries.push_back(Entry("→", "Move right"));
      entries.push_back(Entry("↑", "Move up"));
      entries.push_back(Entry("↓", "Move down"));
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
  delwin(board_win);
  delwin(debug_win);

  board_win = newwin(BOARD_HEIGHT +2, BOARD_WIDTH +2, 2, 1); // +2 for border
  debug_win = newwin(9, 13, 2, 3 + BOARD_WIDTH);
}

int main() {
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
  init_pair(2, COLOR_BLACK, COLOR_GREEN);   // plane

  // init graphics
  reset_graphics();

  // init game data
  board.x_coord = getmaxx(board_win) / 2;
  board.y_coord = getmaxy(board_win) / 2;

  // begin game!
statemachine:
  int c = 0;
  int lastmaxx = getmaxx(stdscr), lastmaxy = getmaxy(stdscr);
  do {
    // if the terminal is resized, ncurses stretches to match
    // this however stretches windows, thus distorting the window box
    if (getmaxx(stdscr) != lastmaxx || getmaxy(stdscr) != lastmaxy)
      reset_graphics();
    refresh();
    draw_topbar();
    draw_helpbar(state);
    switch (state) {
      case STATE_WELCOME:
        if (c == '\n' || c == ' ' || c == KEY_UP) {
          state = STATE_FLY;
          goto statemachine; // immediately redray next scene - otherwise user must press keys twice to draw new scene
        }
        draw_welcome_screen();
        break;
      case STATE_FLY:
        if (c == KEY_LEFT)
          board.x_coord = wrap(--board.x_coord, 0, BOARD_WIDTH -1);
        if (c == KEY_RIGHT)
          board.x_coord = wrap(++board.x_coord, 0, BOARD_WIDTH -1);
        if (c == KEY_UP)
          board.y_coord = wrap(--board.y_coord, 0, BOARD_HEIGHT -1);
        if (c == KEY_DOWN)
          board.y_coord = wrap(++board.y_coord, 0, BOARD_HEIGHT -1);      
        draw_gameboard();
        draw_debug(c);
        break;
    }
    c = getch();
    clear();
  } while (c != 'q');

  // shutdown
  endwin();
}
