#include "Map.h"

Map::Map(std::string name) {
  this->name = name;
}

Map::~Map() {}

std::string Map::GetName() {
  return name;
}