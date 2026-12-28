#include "mtl_section.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string trimmed(const std::string& text) {
    const auto begin = text.find_first_not_of(" \t\r");
    const auto end   = text.find_last_not_of(" \t\r");
    return begin == std::string::npos ? "" : text.substr(begin, end - begin + 1);
}

bool is_number(const std::string& text) {
    char* end = nullptr;
    std::strtof(text.c_str(), &end);
    return !text.empty() && *end == '\0';
}

}    // namespace

std::optional<MtlSection> MtlSection::read(const std::string& file, const std::string& name) {
    std::ifstream             stream(file);
    std::optional<MtlSection> section;
    for (std::string line; std::getline(stream, line);) {
        std::istringstream words(line);
        std::string        keyword;
        std::string        value;
        words >> keyword;
        std::getline(words, value);
        value = trimmed(value);

        if (keyword == "newmtl") {
            if (section) {
                break;
            }
            if (value == name) {
                section.emplace();
            }
        } else if (section && !keyword.empty() && keyword[0] != '#') {
            section->values_[keyword] = value;
        }
    }
    return section;
}

std::optional<float> MtlSection::number(const std::string& keyword) const {
    const auto it = values_.find(keyword);
    if (it == values_.end()) {
        return std::nullopt;
    }
    std::istringstream words(it->second);
    float              value = 0.0f;
    if (!(words >> value)) {
        throw std::runtime_error("invalid value for " + keyword);
    }
    return value;
}

std::optional<Vec3f> MtlSection::color(const std::string& keyword) const {
    const auto it = values_.find(keyword);
    if (it == values_.end()) {
        return std::nullopt;
    }
    std::istringstream words(it->second);
    Vec3f              value;
    if (!(words >> value[0])) {
        throw std::runtime_error("invalid value for " + keyword);
    }
    if (!(words >> value[1] >> value[2])) {
        value = Vec3f {value[0], value[0], value[0]};    // a single number means grey
    }
    return value;
}

std::optional<std::string> MtlSection::texture(const std::string& keyword) const {
    const auto it = values_.find(keyword);
    if (it == values_.end()) {
        return std::nullopt;
    }
    std::string rest = it->second;
    // Options such as "-bm 0.5" or "-s 1 1 1" come before the file name, which may contain spaces.
    while (!rest.empty() && rest[0] == '-') {
        std::istringstream words(rest);
        std::string        option;
        words >> option;
        const bool     takes_vector  = option == "-o" || option == "-s" || option == "-t";
        const int      max_arguments = takes_vector ? 3 : (option == "-mm" ? 2 : 1);
        std::streampos position      = words.tellg();
        for (int i = 0; i < max_arguments; ++i) {
            std::string argument;
            words >> argument;
            if ((takes_vector && !is_number(argument)) || words.tellg() == std::streampos(-1)) {
                break;    // already the file name
            }
            position = words.tellg();
        }
        if (position == std::streampos(-1)) {
            return std::nullopt;
        }
        rest = trimmed(rest.substr(static_cast<std::size_t>(position)));
    }
    if (rest.empty()) {
        return std::nullopt;
    }
    std::replace(rest.begin(), rest.end(), '\\', '/');    // files written on Windows
    return rest;
}
