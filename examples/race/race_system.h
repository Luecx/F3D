#pragma once

#include "autopilot.h"
#include "car_physics.h"
#include "car_view.h"
#include "driver_keys.h"
#include "ecs/ecs.h"
#include "hud.h"
#include "race.h"
#include "race_camera.h"
#include "race_scene.h"

#include <optional>

struct GLFWwindow;

/** @brief Runs the game: input, physics with a constant time step, cars, camera and texts. */
class RaceSystem : public ecs::System {
    public:
    /// @param demo The autopilot drives instead of the player.
    RaceSystem(MasterRenderer& renderer, GLFWwindow* window, RaceScene& scene, const Track& track, CollisionWorld& world, const Landscape& landscape, bool demo);

    void process(ecs::ECS* ecs, double delta) override;

    /// Everything except the texts, for runs in which not every step is drawn.
    void advance(double delta);

    private:
    void        handle_keys();
    void        step();
    void        restart();
    void        show(float delta);
    void        draw_texts(float delta);

    GLFWwindow* window_;
    RaceScene&  scene_;
    bool        demo_;
    const Track& track_;
    CarPhysics  car_;
    Race        race_;
    std::optional<Autopilot> autopilot_;    ///< Only in the demo.
    DriverKeys  keys_;
    CarView     car_view_;
    CarView     ghost_view_;
    RaceCamera  camera_;
    Hud         hud_;

    CarState    before_;            ///< One step before the current state, frames lie between the two.
    double      waiting_ {0.0};     ///< Time that is not simulated yet.
    double      rest_ {0.0};        ///< Since the finish.
    int         demo_runs_ {0};
    int         teleports_ {0};
};
