#include "relay_game.hpp"

#include <iostream>

using namespace std;
using namespace relay;

void task1() {
    cout << "~~~ Task 1 ~~~\n";
    Level level = trainingLevel();
    for (string line : drawLevel(level)) cout << line << "\n";
    vector<Cell> path;
    findPath(level, Cell{2, 0}, Cell{2, 4}, path);
    cout << "Gate open at start: no\n";
    cout << "findPath(A3, E3): ";
    for (Cell c : path) cout << cellName(c) << " ";
    cout << "\n";
    Plans plans;
    string msg;
    appendRoute(level, plans, RUNNER, Cell{2, 4}, msg);
    cout << "Runner -> E3: " << msg << " | plan: " << planText(plans, RUNNER) << "\n";
    appendRoute(level, plans, RUNNER, Cell{1, 2}, msg);
    cout << "Runner -> C2: " << msg << " | plan: " << planText(plans, RUNNER) << "\n";
    appendRoute(level, plans, RUNNER, Cell{2, 7}, msg);
    cout << "Runner -> H3: " << msg << " | plan: " << planText(plans, RUNNER) << "\n";
    appendRoute(level, plans, RUNNER, Cell{2, 4}, msg);
    cout << "Runner -> E3 again: " << msg << " | plan: " << planText(plans, RUNNER) << "\n\n";
}

int main() {
    task1();
    return 0;
}
