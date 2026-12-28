#include "check.h"
#include "components/instances.h"

namespace {

float x_of(const Instances& instances, InstanceId id) {
    return instances.find(id)->transform(0, 3);
}

void ids_survive_the_removal_of_others() {
    Instances  instances;
    const auto a = instances.add(Vec3f {1.0f, 0.0f, 0.0f});
    const auto b = instances.add(Vec3f {2.0f, 0.0f, 0.0f});
    const auto c = instances.add(Vec3f {3.0f, 0.0f, 0.0f});
    CHECK(instances.remove(a));
    CHECK(instances.count() == 2);
    CHECK(x_of(instances, b) == 2.0f);
    CHECK(x_of(instances, c) == 3.0f);
    CHECK(instances.remove(c));
    CHECK(x_of(instances, b) == 2.0f);
}

void removed_ids_never_refer_to_new_instances() {
    Instances  instances;
    const auto old_id = instances.add(Vec3f {1.0f, 0.0f, 0.0f});
    instances.remove(old_id);
    const auto new_id = instances.add(Vec3f {2.0f, 0.0f, 0.0f});
    CHECK(old_id != new_id);
    CHECK(!instances.find(old_id));
    CHECK(!instances.set_transform(old_id, Vec3f {9.0f, 0.0f, 0.0f}));
    CHECK(!instances.remove(old_id));
    CHECK(x_of(instances, new_id) == 2.0f);

    instances.clear();
    CHECK(instances.count() == 0);
    CHECK(!instances.find(new_id));
    CHECK(!instances.find(InstanceId {}));
}

void bounds_contain_only_visible_instances() {
    BoundingBox model;
    model.add(Vec3f {-1.0f, -1.0f, -1.0f});
    model.add(Vec3f {1.0f, 1.0f, 1.0f});

    Instances instances;
    instances.add(Vec3f {0.0f, 0.0f, 0.0f});
    const auto far = instances.add(Vec3f {10.0f, 0.0f, 0.0f});
    CHECK(instances.world_bounds(model).max()[0] == 11.0f);
    instances.set_visible(far, false);
    CHECK(instances.world_bounds(model).max()[0] == 1.0f);
    instances.set_visible(far, true);
    instances.set_transform(far, Vec3f {20.0f, 0.0f, 0.0f});
    CHECK(instances.world_bounds(model).max()[0] == 21.0f);
}

}    // namespace

int main() {
    // None of this needs OpenGL, the buffer is only created by sync().
    ids_survive_the_removal_of_others();
    removed_ids_never_refer_to_new_instances();
    bounds_contain_only_visible_instances();
    return check::result();
}
