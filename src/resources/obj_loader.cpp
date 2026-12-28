#include "obj_loader.h"

#include "obj_parser.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>

MeshGeometry ObjLoader::load(const std::string& file) const {
    std::ifstream stream(file);
    if (!stream) {
        throw std::runtime_error("file not found");
    }

    ObjParser   parser(std::filesystem::path(file).parent_path());
    std::string line;
    for (int number = 1; std::getline(stream, line); ++number) {
        try {
            parser.parse_line(line);
        } catch (const std::exception& error) {
            throw std::runtime_error("line " + std::to_string(number) + ": " + error.what());
        }
    }
    return parser.finish();
}
