#include "relay_game.hpp"

#include <algorithm>

using namespace std;

namespace relay {

int dr[4] = {-1, 0, 1, 0};
int dc[4] = {0, 1, 0, -1};

string robotName(int robot) {
    string names[3] = {"Engineer", "Scout", "Runner"};
    return names[robot];
}

string cellName(Cell cell) {
    return string(1, 'A' + cell.col) + to_string(cell.row + 1);
}

int levelRows(const Level& level) {
    return level.terrain.size();
}

int levelCols(const Level& level) {
    return level.terrain[0].size();
}

bool inBounds(const Level& level, Cell cell) {
    return cell.row >= 0 && cell.col >= 0 && cell.row < levelRows(level) && cell.col < levelCols(level);
}

bool isWall(const Level& level, Cell cell) {
    return level.terrain[cell.row][cell.col] == '#';
}

Cell robotStart(const Level& level, int robot) {
    if (robot == ENGINEER) return level.engineer;
    if (robot == SCOUT) return level.scout;
    return level.runner;
}

vector<Plans::Command>& planFor(Plans& plans, int robot) {
    if (robot == ENGINEER) return plans.engineer;
    if (robot == SCOUT) return plans.scout;
    return plans.runner;
}

const vector<Plans::Command>& planFor(const Plans& plans, int robot) {
    if (robot == ENGINEER) return plans.engineer;
    if (robot == SCOUT) return plans.scout;
    return plans.runner;
}

string planText(const Plans& plans, int robot) {
    string s;
    for (const Plans::Command& c : planFor(plans, robot)) {
        s += c ? cellName(*c) + " " : "W ";
    }
    if (s == "") return "(empty)";
    s.pop_back();
    return s;
}

vector<vector<int>> bfs(const Level& level, Cell start, bool blockGate, vector<vector<Cell>>& parent) {
    int rows = levelRows(level);
    int cols = levelCols(level);
    vector<vector<int>> dist(rows, vector<int>(cols, -1));
    parent.assign(rows, vector<Cell>(cols, Cell{-1, -1}));
    queue<Cell> q;
    dist[start.row][start.col] = 0;
    q.push(start);
    while (!q.empty()) {
        Cell cur = q.front();
        q.pop();
        for (int d = 0; d < 4; d++) {
            Cell next{cur.row + dr[d], cur.col + dc[d]};
            if (!inBounds(level, next) || isWall(level, next)) continue;
            if (blockGate && next == level.gate) continue;
            if (dist[next.row][next.col] != -1) continue;
            dist[next.row][next.col] = dist[cur.row][cur.col] + 1;
            parent[next.row][next.col] = cur;
            q.push(next);
        }
    }
    return dist;
}

bool findPath(const Level& level, Cell start, Cell goal, vector<Cell>& path, bool blockGate) {
    path.clear();
    if (!inBounds(level, goal) || isWall(level, goal)) return false;
    vector<vector<Cell>> parent;
    vector<vector<int>> dist = bfs(level, start, blockGate, parent);
    if (dist[goal.row][goal.col] == -1) return false;
    Cell cur = goal;
    while (!(cur == start)) {
        path.push_back(cur);
        cur = parent[cur.row][cur.col];
    }
    reverse(path.begin(), path.end());
    return true;
}

Cell plannedEndpoint(const Level& level, const Plans& plans, int robot) {
    Cell end = robotStart(level, robot);
    for (const Plans::Command& c : planFor(plans, robot)) {
        if (c) end = *c;
    }
    return end;
}

bool appendRoute(const Level& level, Plans& plans, int robot, Cell goal, string& message) {
    if (!inBounds(level, goal)) {
        message = cellName(goal) + " rejected: out of bounds";
        return false;
    }
    if (isWall(level, goal)) {
        message = cellName(goal) + " rejected: wall";
        return false;
    }
    vector<Cell> path;
    if (!findPath(level, plannedEndpoint(level, plans, robot), goal, path)) {
        message = cellName(goal) + " rejected: unreachable";
        return false;
    }
    for (Cell c : path) planFor(plans, robot).push_back(c);
    message = robotName(robot) + " +" + to_string(path.size()) + " moves to " + cellName(goal);
    return true;
}

vector<string> drawLevel(const Level& level) {
    vector<string> out;
    string header = "   ";
    for (int c = 0; c < levelCols(level); c++) header += string(1, 'A' + c) + " ";
    out.push_back(header);
    for (int r = 0; r < levelRows(level); r++) {
        string line = to_string(r + 1) + "  ";
        for (int c = 0; c < levelCols(level); c++) {
            Cell cell{r, c};
            char ch = level.terrain[r][c];
            if (cell == level.plate) ch = 'P';
            if (cell == level.switchTile) ch = 'W';
            if (cell == level.gate) ch = 'G';
            if (cell == level.core) ch = 'C';
            if (cell == level.exit) ch = 'X';
            if (cell == level.cartParking) ch = 'K';
            if (cell == level.engineer) ch = 'e';
            if (cell == level.scout) ch = 's';
            if (cell == level.runner) ch = 'r';
            line += string(1, ch) + " ";
        }
        out.push_back(line);
    }
    return out;
}

void appendWait(Plans& plans, int robot) {
    planFor(plans, robot).push_back(nullopt);
}

void clearPlan(Plans& plans, int robot) {
    planFor(plans, robot).clear();
}

Simulation::Simulation() {
    load(trainingLevel());
}

void Simulation::load(const Level& newLevel) {
    level = newLevel;
    reset();
}

void Simulation::reset() {
    for (int r = 0; r < 3; r++) {
        pos[r] = robotStart(level, r);
        queues[r] = queue<Plans::Command>();
        attempted[r] = "-";
        status[r] = "Ready";
        blocked[r] = false;
    }
    cart = level.cartParking;
    cartStatus = "Parked";
    gateOpen = pos[ENGINEER] == level.plate;
    cartFrozen = false;
    hasCore = false;
    tick = 0;
    result = ReplayResult::Running;
    events.clear();
}

void Simulation::start(const Plans& plans) {
    reset();
    for (int r = 0; r < 3; r++) {
        for (const Plans::Command& c : planFor(plans, r)) queues[r].push(c);
    }
}

string Simulation::nextCommand(int robot) const {
    if (queues[robot].empty()) return "none";
    if (!queues[robot].front()) return "Wait";
    return "Move " + cellName(*queues[robot].front());
}

string Simulation::occupant(Cell cell, int self) const {
    for (int r = 0; r < 3; r++) {
        if (r != self && pos[r] == cell) return robotName(r);
    }
    if (cart == cell) return "cart";
    return "";
}

}
