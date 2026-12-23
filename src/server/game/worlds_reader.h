#ifndef WORLDS_READER_H_
#define WORLDS_READER_H_

#include <filesystem>
#include <map>
#include <memory>
#include <vector>
#include <string>

class World;

class WorldsReader {
 private:
  std::map<std::string, std::filesystem::path> world_paths;

  World read_world(const std::filesystem::path& world_path);

 public:
  WorldsReader();

  World generate_world(const std::string& world_name);

  std::vector<std::string> get_world_names();

  std::vector<std::shared_ptr<World>> read_yaml_files(
      const std::filesystem::path& directory);
};

#endif
