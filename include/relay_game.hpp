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

}
