#include <cstdio>
#include <iostream>
#include <vector>

using namespace std;

// Source - https://stackoverflow.com/a/707426
// Posted by Lara Bailey, modified by community. See post 'Timeline' for change
// history Retrieved 2026-08-05, License - CC BY-SA 2.5

int Wrap(int kX, int const kLowerBound, int const kUpperBound) {
  int range_size = kUpperBound - kLowerBound + 1;

  if (kX < kLowerBound)
    kX += range_size * ((kLowerBound - kX) / range_size + 1);

  return kLowerBound + (kX - kLowerBound) % range_size;
}

int main() {

  vector<string> cars = {"Volvo", "BMW", "Ford", "Mazda"};

  // Print vector elements
  for (string car : cars) {
    cout << car << "\n";
  }

  // Get the second element
  cout << cars.at(1) << "\n";

  // Get the third element
  cout << cars.at(2) << "\n";

  cout << Wrap(-1, 0, 5) << "\n";
  cout << Wrap(-2, 0, 5) << "\n";
}
