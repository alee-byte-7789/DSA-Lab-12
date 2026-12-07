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

ReplayResult Simulation::stepTick() {
    if (result != ReplayResult::Running) return result;
    tick++;
    string t = "Tick " + to_string(tick) + " | ";
    for (int r = 0; r < 3; r++) {
        blocked[r] = false;
        string at = cellName(pos[r]);
        if (queues[r].empty()) {
            attempted[r] = "none";
            status[r] = "Idle at " + at;
            continue;
        }
        Plans::Command c = queues[r].front();
        if (!c) {
            queues[r].pop();
            attempted[r] = "Wait";
            status[r] = "Waits at " + at;
            events.push_back(t + robotName(r) + " waits at " + at);
            continue;
        }
        Cell to = *c;
        attempted[r] = "Move " + cellName(to);
        string reason = "";
        if (abs(to.row - pos[r].row) + abs(to.col - pos[r].col) != 1) reason = "not adjacent";
        else if (isWall(level, to)) reason = "wall";
        else if (to == level.gate && !gateOpen) reason = "closed gate";
        else reason = occupant(to, r);
        if (reason != "") {
            blocked[r] = true;
            blockedCell[r] = to;
            blockedReason[r] = reason;
            status[r] = cellName(to) + " blocked by " + reason + ", Move retained";
            events.push_back(t + robotName(r) + " at " + at + " | " + cellName(to) + " blocked by " + reason + " | Move retained");
            continue;
        }
        queues[r].pop();
        pos[r] = to;
        status[r] = "Moves to " + cellName(to);
        if (r == ENGINEER) {
            bool open = pos[ENGINEER] == level.plate;
            if (open && !gateOpen) status[r] += ", opens gate";
            if (!open && gateOpen) status[r] += ", gate closes";
            gateOpen = open;
        }
        if (r == SCOUT && to == level.switchTile && !cartFrozen) {
            cartFrozen = true;
            status[r] += ", freezes cart at " + cellName(cart);
        }
        if (r == RUNNER && to == level.core) {
            hasCore = true;
            status[r] += ", collects core";
        }
        events.push_back(t + robotName(r) + " " + status[r]);
        if (r == RUNNER && to == level.exit && hasCore) {
            status[r] += ", delivers core";
            cartStatus = (cartFrozen ? "Frozen at " : "At ") + cellName(cart);
            result = ReplayResult::Delivered;
            events.push_back(t + "Core delivered, mission won");
            return result;
        }
    }
    if (cartFrozen) {
        cartStatus = "Frozen at " + cellName(cart);
    } else {
        Cell other = cart == level.cartParking ? level.exit : level.cartParking;
        string who = occupant(other, -1);
        if (who == "") {
            cart = other;
            cartStatus = "Moves to " + cellName(cart);
        } else {
            cartStatus = "Stays at " + cellName(cart) + ", " + cellName(other) + " has " + who;
        }
        events.push_back(t + "Cart " + cartStatus);
    }
    if (tick >= tickLimit) {
        result = ReplayResult::Failed;
        events.push_back(t + "Deadline reached, mission failed");
    }
    return result;
}

string Simulation::resultText() const {
    if (result == ReplayResult::Delivered) return "DELIVERED on tick " + to_string(tick);
    if (result == ReplayResult::Failed) return "FAILED after tick " + to_string(tick);
    return "Running";
}

string pad(string s, int width) {
    while (s.size() < width) s += " ";
    return s;
}

vector<string> Simulation::traceLines() const {
    vector<string> out;
    out.push_back("Tick " + to_string(tick));
    for (int r = 0; r < 3; r++) {
        out.push_back("  " + pad(robotName(r), 9) + pad(cellName(pos[r]), 4) + pad(attempted[r], 9) + status[r]);
    }
    out.push_back("  " + pad("Cart", 9) + pad(cellName(cart), 4) + pad("-", 9) + cartStatus);
    string core = hasCore ? "carried by Runner" : "on " + cellName(level.core);
    out.push_back("  Gate " + string(gateOpen ? "OPEN" : "CLOSED") + " | Core " + core + " | " + resultText());
    return out;
}

vector<string> carveMaze(mt19937& rng, MazeStats& stats) {
    vector<string> grid(7, "#######");
    vector<vector<bool>> visited(7, vector<bool>(7, false));
    vector<Cell> stack;
    grid[1][1] = '.';
    visited[1][1] = true;
    stack.push_back(Cell{1, 1});
    stats.visitedRooms = 1;
    stats.passages = 0;
    while (!stack.empty()) {
        Cell cur = stack.back();
        vector<int> options;
        for (int d = 0; d < 4; d++) {
            int r = cur.row + 2 * dr[d];
            int c = cur.col + 2 * dc[d];
            if (r >= 1 && c >= 1 && r <= 5 && c <= 5 && !visited[r][c]) options.push_back(d);
        }
        if (options.empty()) {
            stack.pop_back();
            continue;
        }
        int d = options[rng() % options.size()];
        Cell next{cur.row + 2 * dr[d], cur.col + 2 * dc[d]};
        grid[cur.row + dr[d]][cur.col + dc[d]] = '.';
        grid[next.row][next.col] = '.';
        visited[next.row][next.col] = true;
        stats.visitedRooms++;
        stats.passages++;
        stack.push_back(next);
    }
    Level temp;
    temp.terrain = grid;
    temp.gate = Cell{-1, -1};
    vector<vector<Cell>> parent;
    vector<vector<int>> dist = bfs(temp, Cell{1, 1}, false, parent);
    stats.reachableFloor = 0;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 7; c++) {
            if (dist[r][c] >= 0) stats.reachableFloor++;
        }
    }
    return grid;
}

Generation generateLevel(unsigned seed, bool forceReject) {
    Generation g;
    g.success = false;
    g.level = trainingLevel();
    mt19937 rng(seed);
    Simulation trial;
    ReplayHooks hooks;
    hooks.start = [&trial](const Level& lv, const Plans& p) {
        trial.load(lv);
        trial.start(p);
    };
    hooks.step = [&trial]() {
        return trial.stepTick();
    };
    int attempt = 0;
    while (attempt < 100) {
        MazeStats stats;
        Level lv;
        lv.terrain = carveMaze(rng, stats);
        lv.gate = Cell{-1, -1};
        if (stats.visitedRooms != 9 || stats.passages != 8 || stats.reachableFloor != 17) {
            attempt++;
            g.log.push_back("Attempt " + to_string(attempt) + ": maze check failed");
            continue;
        }
        int room = rng() % 9;
        Cell runner{1 + 2 * (room / 3), 1 + 2 * (room % 3)};
        vector<vector<Cell>> parent;
        vector<vector<int>> dist = bfs(lv, runner, false, parent);
        Cell far = runner;
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                if (dist[r][c] > dist[far.row][far.col]) far = Cell{r, c};
            }
        }
        vector<Cell> route;
        findPath(lv, runner, far, route);
        route.insert(route.begin(), runner);
        lv.cartParking = route.back();
        route.pop_back();
        int moves = route.size() - 1;
        if (moves < 4) {
            attempt++;
            g.log.push_back("Attempt " + to_string(attempt) + ": route of " + to_string(moves) + " moves rejected");
            continue;
        }
        lv.runner = runner;
        lv.exit = route.back();
        lv.gate = route[moves / 2];
        lv.core = route[moves / 2 + 1];
        vector<vector<int>> closed = bfs(lv, runner, true, parent);
        if (closed[lv.core.row][lv.core.col] != -1) {
            attempt++;
            g.log.push_back("Attempt " + to_string(attempt) + ": core reachable with gate closed");
            continue;
        }
        vector<Cell> reachable;
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                if (closed[r][c] >= 0) reachable.push_back(Cell{r, c});
            }
        }
        vector<SupportPlacement> placements = supportPlacements(reachable, route);
        if (placements.empty()) {
            attempt++;
            g.log.push_back("Attempt " + to_string(attempt) + ": not enough off-route tiles");
            continue;
        }
        for (SupportPlacement p : placements) {
            if (attempt >= 100) break;
            attempt++;
            if (forceReject) {
                g.log.push_back("Attempt " + to_string(attempt) + ": forced rejection");
                continue;
            }
            lv.engineer = p.engineer;
            lv.plate = p.plate;
            lv.scout = p.scout;
            lv.switchTile = p.switchTile;
            Plans direct;
            vector<Cell> path;
            if (!findPath(lv, p.engineer, p.plate, path, true)) continue;
            for (Cell c : path) direct.engineer.push_back(c);
            if (!findPath(lv, p.scout, p.switchTile, path, true)) continue;
            for (Cell c : path) direct.scout.push_back(c);
            for (int i = 1; i < route.size(); i++) direct.runner.push_back(route[i]);
            optional<WinningReplay> win = validateReplay(lv, direct, hooks);
            if (!win) {
                g.log.push_back("Attempt " + to_string(attempt) + ": replay failed");
                continue;
            }
            g.success = true;
            g.attempt = attempt;
            g.deliveryTick = win->deliveryTick;
            g.stats = stats;
            g.level = lv;
            g.plans = win->plans;
            g.log.push_back("Attempt " + to_string(attempt) + ": accepted, delivery on tick " + to_string(win->deliveryTick));
            return g;
        }
    }
    g.attempt = attempt;
    g.log.push_back("Generation failed after " + to_string(attempt) + " attempts, fixed map loaded");
    return g;
}

bool sameLayout(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout && a.runner == b.runner &&
           a.plate == b.plate && a.gate == b.gate && a.switchTile == b.switchTile && a.core == b.core &&
           a.exit == b.exit && a.cartParking == b.cartParking;
}

}
