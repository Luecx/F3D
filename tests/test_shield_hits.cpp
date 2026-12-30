#include "check.h"
#include "ecs/ecs.h"
#include "shield/shield_hit_system.h"
#include "shield/shield_hits.h"

namespace {

void test_hits_vanish_after_their_lifetime() {
    ShieldHits hits;
    hits.add(Vec3f {1.0f, 0.0f, 0.0f});
    hits.advance(0.6f * ShieldHits::LIFETIME);
    hits.add(Vec3f {0.0f, 1.0f, 0.0f}, 0.5f);
    CHECK(hits.all().size() == 2);
    hits.advance(0.6f * ShieldHits::LIFETIME);
    CHECK(hits.all().size() == 1);
    CHECK(hits.all()[0].strength == 0.5f);
    CHECK(check::near(hits.all()[0].age, 0.6f * ShieldHits::LIFETIME));
}

void test_new_hits_replace_the_oldest() {
    ShieldHits hits;
    for (std::size_t i = 0; i <= ShieldHits::MAX_HITS; ++i) {
        hits.add(Vec3f {static_cast<float>(i), 0.0f, 0.0f});
    }
    CHECK(hits.all().size() == ShieldHits::MAX_HITS);
    CHECK(hits.all().front().position[0] == 1.0f);
    CHECK(hits.all().back().position[0] == static_cast<float>(ShieldHits::MAX_HITS));
}

void test_system_moves_the_waves() {
    ecs::ECS   ecs;
    const auto id = ecs.spawn(true);
    ecs[id].assign<ShieldHits>();
    ecs[id].get<ShieldHits>()->add(Vec3f {0.0f, 0.0f, 0.0f});
    ecs.create_system<ShieldHitSystem>();
    ecs.process(0.25);
    CHECK(check::near(ecs[id].get<ShieldHits>()->all()[0].age, 0.25f));
}

}    // namespace

int main() {
    test_hits_vanish_after_their_lifetime();
    test_new_hits_replace_the_oldest();
    test_system_moves_the_waves();
    return check::result();
}
