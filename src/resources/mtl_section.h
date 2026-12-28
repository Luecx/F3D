#pragma once

#include "../math/mat.h"

#include <map>
#include <optional>
#include <string>

/** @brief The lines of one material in an MTL file. */
class MtlSection {
    public:
    /// Reads the section of a material. Empty if the file or the material does not exist.
    static std::optional<MtlSection> read(const std::string& file, const std::string& name);

    // Each function returns nothing if the keyword is missing.
    std::optional<float>       number(const std::string& keyword) const;
    std::optional<Vec3f>       color(const std::string& keyword) const;
    std::optional<std::string> texture(const std::string& keyword) const;    ///< File name without options.

    private:
    std::map<std::string, std::string> values_;
};
