#ifndef MAP_H
#define MAP_H

#include <string>

class Map {
 public:
  Map(std::string name);

  virtual ~Map();

  std::string GetName();

 protected:
  std::string name;
};

#endif