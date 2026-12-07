#pragma once

#include "relay_support.hpp"

#include <queue>
#include <random>
#include <string>
#include <vector>

namespace relay {

enum RobotId { ENGINEER = 0, SCOUT = 1, RUNNER = 2 };

std::string robotName(int robot);
std::string cellName(Cell cell);
int levelRows(const Level& level);
int levelCols(const Level& level);
bool inBounds(const Level& level, Cell cell);
bool isWall(const Level& level, Cell cell);
Cell robotStart(const Level& level, int robot);
std::vector<Plans::Command>& planFor(Plans& plans, int robot);
const std::vector<Plans::Command>& planFor(const Plans& plans, int robot);
std::string planText(const Plans& plans, int robot);

std::vector<std::vector<int>> bfs(const Level& level, Cell start, bool blockGate, std::vector<std::vector<Cell>>& parent);
bool findPath(const Level& level, Cell start, Cell goal, std::vector<Cell>& path, bool blockGate = false);

Cell plannedEndpoint(const Level& level, const Plans& plans, int robot);
bool appendRoute(const Level& level, Plans& plans, int robot, Cell goal, std::string& message);
std::vector<std::string> drawLevel(const Level& level);

void appendWait(Plans& plans, int robot);
void clearPlan(Plans& plans, int robot);

class Simulation {
public:
    Level level;
    Cell pos[3];
    Cell cart;
    std::queue<Plans::Command> queues[3];
    bool gateOpen;
    bool cartFrozen;
    bool hasCore;
    int tick;
    ReplayResult result;
    std::vector<std::string> events;
    std::string attempted[3];
    std::string status[3];
    std::string cartStatus;
    bool blocked[3];
    Cell blockedCell[3];
    std::string blockedReason[3];

    Simulation();
    void load(const Level& newLevel);
    void reset();
    void start(const Plans& plans);
    std::string nextCommand(int robot) const;
    std::string occupant(Cell cell, int self) const;
    ReplayResult stepTick();
    std::string resultText() const;
    std::vector<std::string> traceLines() const;
};

struct MazeStats {
    int visitedRooms;
    int passages;
    int reachableFloor;
};

std::vector<std::string> carveMaze(std::mt19937& rng, MazeStats& stats);

struct Generation {
    bool success;
    int attempt;
    int deliveryTick;
    MazeStats stats;
    Level level;
    Plans plans;
    std::vector<std::string> log;
};

Generation generateLevel(unsigned seed, bool forceReject = false);
bool sameLayout(const Level& a, const Level& b);

}
