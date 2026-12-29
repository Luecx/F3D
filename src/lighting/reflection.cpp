#include "reflection.h"

#include <algorithm>

void Reflection::update() {
    const int size = std::max(resolution, 1);
    if (source != ReflectionSource::World) {
        map_.reset();
    } else if (!map_ || map_->resolution() != size) {
        map_ = std::make_unique<ReflectionMap>(size);
    }
}
