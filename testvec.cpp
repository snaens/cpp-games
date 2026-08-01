#include <vector>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {

vector<string> cars = {"Volvo", "BMW", "Ford", "Mazda"};

// Print vector elements
for (string car : cars) {
  cout << car << "\n";
}

// Get the second element
cout << cars.at(1);

// Get the third element
cout << cars.at(2);

}
