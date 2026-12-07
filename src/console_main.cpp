#include "relay_game.hpp"

#include <iostream>

using namespace std;
using namespace relay;

void printPlans(const Plans& plans) {
    for (int r = 0; r < 3; r++) {
        cout << "  " << robotName(r) << ": " << planText(plans, r) << "\n";
    }
}

Simulation runTrace(const Level& level, const Plans& plans, bool print) {
    Simulation sim;
    sim.load(level);
    sim.start(plans);
    while (sim.stepTick() == ReplayResult::Running) {
        if (print) {
            for (string line : sim.traceLines()) cout << line << "\n";
        }
    }
    if (print) {
        for (string line : sim.traceLines()) cout << line << "\n";
    }
    return sim;
}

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

void task2() {
    cout << "~~~ Task 2 ~~~\n";
    Level level = trainingLevel();
    Plans plans;
    string msg;
    appendRoute(level, plans, ENGINEER, Cell{1, 1}, msg);
    appendWait(plans, ENGINEER);
    appendWait(plans, ENGINEER);
    appendRoute(level, plans, ENGINEER, Cell{1, 0}, msg);
    appendRoute(level, plans, SCOUT, Cell{3, 1}, msg);
    appendRoute(level, plans, RUNNER, Cell{2, 4}, msg);
    cout << "Editable command lists:\n";
    printPlans(plans);
    for (int r = 0; r < 3; r++) {
        cout << "  " << robotName(r) << " endpoint " << cellName(plannedEndpoint(level, plans, r)) << "\n";
    }
    Simulation sim;
    sim.load(level);
    sim.start(plans);
    cout << "Queues after start:\n";
    for (int r = 0; r < 3; r++) {
        cout << "  " << robotName(r) << " size " << sim.queues[r].size() << ", front " << sim.nextCommand(r) << "\n";
    }
    clearPlan(plans, SCOUT);
    cout << "Clear Scout plan: Scout " << planText(plans, SCOUT) << ", Runner " << planText(plans, RUNNER) << "\n\n";
}

void task3() {
    Level level = trainingLevel();
    cout << "~~~ Task 3-4: Successful plan ~~~\n";
    Plans plans = trainingPlan();
    printPlans(plans);
    runTrace(level, plans, true);
    cout << "\n";
}

int main() {
    task1();
    task2();
    task3();
    return 0;
}
