#include "check.h"
#include "particles/particle_slots.h"

namespace {

void test_slots_are_used_in_a_circle() {
    ParticleSlots slots(5);
    auto          range = slots.take(3.0f);
    CHECK(range.first == 0 && range.count == 3);
    range = slots.take(4.0f);
    CHECK(range.first == 3 && range.count == 4);    // 3, 4, 0, 1
    CHECK(slots.oldest() == 2);
}

void test_small_amounts_add_up() {
    ParticleSlots slots(100);
    int           count = 0;
    for (int i = 0; i < 40; ++i) {
        count += slots.take(0.25f).count;
    }
    CHECK(count == 10);
    CHECK(slots.oldest() == 10);
}

void test_never_more_than_all_slots() {
    ParticleSlots slots(8);
    CHECK(slots.take(1000.0f).count == 8);
    CHECK(slots.take(0.0f).count == 0);
    CHECK(slots.take(-3.0f).count == 0);
}

}    // namespace

int main() {
    test_slots_are_used_in_a_circle();
    test_small_amounts_add_up();
    test_never_more_than_all_slots();
    return check::result();
}
