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

int firstBlockedTick(const Level& level, const Plans& plans, int robot, string& front, string& reason) {
    Simulation sim;
    sim.load(level);
    sim.start(plans);
    while (sim.result == ReplayResult::Running) {
        sim.stepTick();
        if (sim.blocked[robot]) {
            front = sim.nextCommand(robot);
            reason = sim.blockedReason[robot];
            return sim.tick;
        }
    }
    return -1;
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

void task4() {
    Level level = trainingLevel();
    cout << "~~~ Task 4: Repair, both Engineer waits removed ~~~\n";
    Plans broken = trainingPlan();
    broken.engineer = {Cell{1, 1}, Cell{1, 0}};
    printPlans(broken);
    string front;
    string reason;
    int t = firstBlockedTick(level, broken, RUNNER, front, reason);
    cout << "Prediction: Runner blocked on tick 2, front stays Move C3\n";
    runTrace(level, broken, true);
    cout << "Observed: first blocked tick " << t << " (" << reason << "), Runner queue front " << front << "\n\n";

    cout << "~~~ Task 4: Repair, fewest Engineer waits ~~~\n";
    for (int waits = 0; waits <= 2; waits++) {
        Plans p = trainingPlan();
        p.engineer.clear();
        p.engineer.push_back(Cell{1, 1});
        for (int i = 0; i < waits; i++) p.engineer.push_back(nullopt);
        p.engineer.push_back(Cell{1, 0});
        Simulation sim = runTrace(level, p, false);
        cout << "Engineer waits = " << waits << " -> " << sim.resultText() << "\n";
        if (sim.result == ReplayResult::Delivered) {
            printPlans(p);
            runTrace(level, p, true);
            break;
        }
    }
    cout << "\n";
}

void checks() {
    Level level = trainingLevel();
    cout << "~~~ Task 4: Additional checks ~~~\n";

    Plans a = trainingPlan();
    a.scout.clear();
    Simulation s1;
    s1.load(level);
    s1.start(a);
    int cartBlock = -1;
    while (s1.stepTick() == ReplayResult::Running) {
        if (s1.blocked[RUNNER] && s1.blockedReason[RUNNER] == "cart" && cartBlock == -1) cartBlock = s1.tick;
    }
    cout << "1) Clear Scout plan\n";
    cout << "   Expected: cart blocks E3 on tick 4, Runner wins on tick 5\n";
    cout << "   Observed: cart blocks E3 on tick " << cartBlock << ", " << s1.resultText() << "\n";

    Plans b = trainingPlan();
    b.scout.insert(b.scout.begin(), nullopt);
    Simulation s2 = runTrace(level, b, false);
    cout << "2) Delay Scout by one tick\n";
    cout << "   Expected: cart frozen on E3, no delivery by tick 12\n";
    cout << "   Observed: cart " << s2.cartStatus << ", " << s2.resultText() << "\n";

    Plans c = trainingPlan();
    Plans before = c;
    string msg;
    bool ok = appendRoute(level, c, RUNNER, Cell{1, 2}, msg);
    bool same = true;
    for (int r = 0; r < 3; r++) {
        if (planText(c, r) != planText(before, r)) same = false;
    }
    cout << "3) Append waypoint C2\n";
    cout << "   Expected: wall rejected, commands intact\n";
    cout << "   Observed: " << (ok ? "accepted" : msg) << ", commands " << (same ? "intact" : "changed") << "\n";

    Plans d = trainingPlan();
    Simulation s4;
    s4.load(level);
    s4.start(d);
    while (s4.stepTick() == ReplayResult::Running) {
    }
    vector<string> firstRun = s4.events;
    string firstResult = s4.resultText();
    s4.reset();
    s4.start(d);
    while (s4.stepTick() == ReplayResult::Running) {
    }
    cout << "4) Reset and repeat\n";
    cout << "   Expected: same events and outcome\n";
    cout << "   Observed: " << firstRun.size() << " vs " << s4.events.size() << " events, "
         << (firstRun == s4.events ? "identical" : "different") << ", " << firstResult << " / " << s4.resultText() << "\n\n";
}

void task5(unsigned seed) {
    cout << "~~~ Task 5 ~~~\n";
    mt19937 rng(seed);
    MazeStats stats;
    vector<string> grid = carveMaze(rng, stats);
    cout << "Seed: " << seed << "\n";
    for (string line : grid) {
        for (char ch : line) cout << ch << " ";
        cout << "\n";
    }
    cout << "Visited rooms: " << stats.visitedRooms << " (expected 9)\n";
    cout << "Carved passages: " << stats.passages << " (expected 8)\n";
    cout << "Floor reachable by BFS: " << stats.reachableFloor << " (expected 17)\n\n";
}

void task6(unsigned seed) {
    cout << "~~~ Task 6 ~~~\n";
    cout << "Seed: " << seed << "\n";
    Generation g = generateLevel(seed);
    for (string line : g.log) cout << "  " << line << "\n";
    if (!g.success) {
        cout << "Generation failed, fixed map loaded\n";
        return;
    }
    cout << "Accepted attempt: " << g.attempt << "\n";
    for (string line : drawLevel(g.level)) cout << line << "\n";
    cout << "r Runner " << cellName(g.level.runner) << ", G gate " << cellName(g.level.gate) << ", C core "
         << cellName(g.level.core) << ", X exit " << cellName(g.level.exit) << ", K parking " << cellName(g.level.cartParking) << "\n";
    cout << "e Engineer " << cellName(g.level.engineer) << ", P plate " << cellName(g.level.plate) << ", s Scout "
         << cellName(g.level.scout) << ", W switch " << cellName(g.level.switchTile) << "\n";
    vector<vector<Cell>> parent;
    vector<vector<int>> dist = bfs(g.level, g.level.runner, true, parent);
    cout << "Core reachable with gate blocked: " << (dist[g.level.core.row][g.level.core.col] == -1 ? "no" : "yes") << "\n";
    cout << "Winning replay plan:\n";
    printPlans(g.plans);
    Simulation sim = runTrace(g.level, g.plans, false);
    cout << "Replay result: " << sim.resultText() << "\n";
    Generation again = generateLevel(seed);
    cout << "Same seed again: " << (sameLayout(g.level, again.level) && again.attempt == g.attempt ? "identical layout" : "different layout") << "\n";
    Generation forced = generateLevel(seed, true);
    cout << "Forced rejection: " << (forced.success ? "accepted" : forced.log.back()) << "\n\n";
}

int main() {
    unsigned seed;
    cout << "Enter seed: ";
    cin >> seed;
    cout << "\n";
    task1();
    task2();
    task3();
    task4();
    checks();
    task5(seed);
    task6(seed);
    return 0;
}
