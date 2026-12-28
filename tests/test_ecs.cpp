#include "check.h"
#include "ecs/ecs.h"

namespace {

struct Health : public ecs::ComponentOf<Health> {
    explicit Health(int* destroyed = nullptr)
        : destroyed(destroyed) {}
    ~Health() override {
        if (destroyed) {
            ++*destroyed;
        }
    }
    int* destroyed;
};

struct Name : public ecs::ComponentOf<Name> {};

struct CountingSystem : public ecs::System {
    explicit CountingSystem(int& calls)
        : calls(calls) {}
    void process(ecs::ECS*, double) override {
        ++calls;
    }
    int& calls;
};

template<typename... T>
int count(ecs::ECS& ecs) {
    int result = 0;
    for (auto& entity : ecs.each<T...>()) {
        (void) entity;
        ++result;
    }
    return result;
}

void iterating_before_the_first_component_keeps_the_list_correct() {
    ecs::ECS scene;
    CHECK(count<Health>(scene) == 0);
    const auto id = scene.spawn(true);
    scene[id].assign<Health>();
    CHECK(count<Health>(scene) == 1);
    scene[id].remove_component<Health>();
    CHECK(count<Health>(scene) == 0);
}

void inactive_entities_are_skipped() {
    ecs::ECS   scene;
    const auto id = scene.spawn(true);
    scene[id].assign<Health>();
    scene[id].assign<Name>();
    CHECK((count<Health, Name>(scene) == 1));
    scene[id].deactivate();
    CHECK(count<Health>(scene) == 0);
    scene[id].activate();
    CHECK(count<Health>(scene) == 1);
}

void components_are_destroyed_exactly_once() {
    int destroyed = 0;
    {
        ecs::ECS   scene;
        const auto first = scene.spawn(true);
        scene[first].assign<Health>(&destroyed);
        auto* address = scene[first].get<Health>();
        for (int i = 0; i < 1000; ++i) {
            scene[scene.spawn(true)].assign<Health>(&destroyed);
        }
        CHECK(scene[first].get<Health>() == address);
        scene.destroy_entity(first);
        CHECK(destroyed == 1);
        scene.destroy_entity(first);
        CHECK(destroyed == 1);
        CHECK(count<Health>(scene) == 1000);
    }
    CHECK(destroyed == 1001);
}

void systems_run_once_per_step() {
    ecs::ECS scene;
    int      calls = 0;
    scene.create_system<CountingSystem>(calls);
    scene.process(0.1);
    scene.process(0.1);
    CHECK(calls == 2);
}

}    // namespace

int main() {
    iterating_before_the_first_component_keeps_the_list_correct();
    inactive_entities_are_skipped();
    components_are_destroyed_exactly_once();
    systems_run_once_per_step();
    return check::result();
}
