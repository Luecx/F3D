#include "camera/camera_controller.h"
#include "camera/perspective_camera.h"
#include "check.h"
#include "components/instances.h"
#include "components/model_component.h"
#include "gldata/window_fbo_data.h"
#include "lighting/directional_light.h"
#include "lighting/point_light.h"
#include "lighting/reflection.h"
#include "lighting/spot_light.h"
#include "material/pbr_material.h"
#include "material/unlit_material.h"
#include "math/transformation.h"
#include "material/hologram_material.h"
#include "material/shield_material.h"
#include "particles/burning.h"
#include "particles/burning_system.h"
#include "particles/fire.h"
#include "particles/jet_flame.h"
#include "particles/particle_emitter.h"
#include "rendering/renderer_master.h"
#include "scene/camera_view.h"
#include "shield/shield_hits.h"
#include "test_window.h"
#include "views/display.h"
#include "views/portal.h"
#include "views/view.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {

constexpr int WIDTH  = 640;
constexpr int HEIGHT = 360;

/// A scene of its own with a camera that looks along -z. Images are saved if F3D_TEST_IMAGE_DIRECTORY is set.
class TestScene {
    public:
    TestScene() {
        ready_ = renderer.initialize(test_window_settings(WIDTH, HEIGHT));
        if (ready_) {
            camera_ = spawn_with(Transformation(Vec3f {0.0f, 0.0f, 10.0f}));
            ecs()[camera_].assign<PerspectiveCamera>();
            renderer.set_active_camera(camera_);
            renderer.set_background(Vec3f {0.0f, 0.0f, 0.0f});
        }
    }

    bool ready() const {
        return ready_;
    }
    ecs::ECS& ecs() {
        return renderer.ecs();
    }
    ResourceManager& resources() {
        return renderer.resources();
    }
    CameraController& controller() {
        if (!ecs()[camera_].get<CameraController>()) {
            ecs()[camera_].assign<CameraController>();
        }
        return *ecs()[camera_].get<CameraController>();
    }
    Transformation& camera() {
        return *ecs()[camera_].get<Transformation>();
    }

    ecs::EntityID camera_id() const {
        return camera_;
    }

    ecs::EntityID spawn_with(const Transformation& transform) {
        const auto id = ecs().spawn(true);
        ecs()[id].assign<Transformation>(transform);
        return id;
    }

    Instances& add_model(const ResourceHandle<ModelData>& model, bool casts_shadows = true, bool double_sided = false) {
        const auto id = ecs().spawn(true);
        ecs()[id].assign<ModelComponent>(model, casts_shadows, double_sided);
        ecs()[id].assign<Instances>();
        return *ecs()[id].get<Instances>();
    }

    ResourceHandle<ModelData> quad(std::unique_ptr<Material> material) {
        const std::string file = std::string(F3D_TEST_ASSET_DIRECTORY) + "/quad.obj";
        return resources().get_model(file, {{"Surface", resources().add_material("test", std::move(material))}});
    }

    void render(const std::string& name) {
        resources().finish_loading();
        renderer.render_frame();
        pixels_ = WindowFBOData::read_pixels(WIDTH, HEIGHT);
        if (const char* directory = std::getenv("F3D_TEST_IMAGE_DIRECTORY")) {
            std::ofstream image(std::filesystem::path(directory) / (name + ".ppm"), std::ios::binary);
            image << "P6\n" << WIDTH << ' ' << HEIGHT << "\n255\n";
            for (int y = HEIGHT - 1; y >= 0; --y) {
                image.write(reinterpret_cast<const char*>(&pixels_[static_cast<std::size_t>(y * WIDTH * 3)]), WIDTH * 3);
            }
        }
    }

    /// Color of a pixel, x and y from -1 to 1 as in clip space.
    std::array<int, 3> pixel(float x, float y) const {
        const int  column = static_cast<int>((x * 0.5f + 0.5f) * (WIDTH - 1));
        const int  row    = static_cast<int>((y * 0.5f + 0.5f) * (HEIGHT - 1));
        const auto index  = static_cast<std::size_t>((row * WIDTH + column) * 3);
        return {pixels_[index], pixels_[index + 1], pixels_[index + 2]};
    }

    /// Number of bright pixels in a part of the image. Pixels are counted from the upper left corner.
    int bright_pixels(int left, int top, int width, int height) const {
        int count = 0;
        for (int y = top; y < top + height; ++y) {
            for (int x = left; x < left + width; ++x) {
                count += pixels_[static_cast<std::size_t>(((HEIGHT - 1 - y) * WIDTH + x) * 3)] > 128;
            }
        }
        return count;
    }

    const std::vector<std::uint8_t>& pixels() const {
        return pixels_;
    }

    int brightness(float x, float y) const {
        const auto color = pixel(x, y);
        return color[0] + color[1] + color[2];
    }

    RendererMaster renderer;

    private:
    bool                      ready_ {false};
    ecs::EntityID             camera_;
    std::vector<std::uint8_t> pixels_;
};

std::unique_ptr<Material> unlit(const Vec3f& color) {
    auto material = std::make_unique<UnlitMaterial>();
    material->set_color(ColorComponent(color));
    return material;
}

std::unique_ptr<PbrMaterial> pbr(const Vec3f& color, float transmission = 0.0f) {
    auto material = std::make_unique<PbrMaterial>();
    material->set_base_color(ColorComponent(color));
    material->set_transmission(FloatComponent(transmission));
    return material;
}

bool similar(const std::array<int, 3>& color, const std::array<int, 3>& expected, int tolerance = 2) {
    for (std::size_t i = 0; i < 3; ++i) {
        if (std::abs(color[i] - expected[i]) > tolerance) {
            return false;
        }
    }
    return true;
}

void unlit_colors_reach_the_screen_unchanged() {
    TestScene scene;
    scene.add_model(scene.quad(unlit(Vec3f {1.0f, 0.2140f, 0.0f}))).add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {3.0f, 3.0f, 1.0f});
    scene.render("unlit");
    CHECK(similar(scene.pixel(0.0f, 0.0f), {255, 127, 0}, 3));    // 0.214 linear is about 0.5 on the screen
    CHECK(similar(scene.pixel(0.9f, 0.9f), {0, 0, 0}));
}

/// The light makes sure that a shadow map was drawn right before the image is cleared.
void nothing_remains_of_the_previous_frame() {
    TestScene scene;
    scene.renderer.set_background(Vec3f {0.0f, 0.0f, 1.0f});
    const auto light = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 6.0f}));
    scene.ecs()[light].assign<SpotLight>();
    scene.ecs()[light].get<SpotLight>()->casts_shadows = true;
    auto&      opaque                                  = scene.add_model(scene.quad(unlit(Vec3f {1.0f, 0.0f, 0.0f})));
    auto&      glass                                   = scene.add_model(scene.quad(pbr(Vec3f {1.0f, 0.0f, 0.0f}, 0.5f)));
    const auto opaque_id                               = opaque.add(Vec3f {-3.0f, 0.0f, 0.0f});
    const auto glass_id                                = glass.add(Vec3f {3.0f, 0.0f, 0.0f});
    scene.render("first_frame");
    const auto background = scene.pixel(0.0f, 0.9f);
    CHECK(background[0] == 0 && background[2] > 100);

    const auto [opaque_x, glass_x] = std::array<float, 2> {-0.3f, 0.3f};
    CHECK(!similar(scene.pixel(opaque_x, 0.0f), background, 10));
    CHECK(!similar(scene.pixel(glass_x, 0.0f), background, 10));
    opaque.set_transform(opaque_id, Vec3f {0.0f, 100.0f, 0.0f});
    glass.set_transform(glass_id, Vec3f {0.0f, 100.0f, 0.0f});
    scene.render("second_frame");
    CHECK(similar(scene.pixel(opaque_x, 0.0f), background));
    CHECK(similar(scene.pixel(glass_x, 0.0f), background));
}

void draw_calls_match_the_design() {
    TestScene  scene;
    const auto model = scene.resources().get_model(std::string(F3D_TEST_ASSET_DIRECTORY) + "/slots.obj");
    auto&      many  = scene.add_model(model);
    for (int i = 0; i < 100; ++i) {
        many.add(Vec3f {(i % 10) * 0.5f - 2.0f, (i / 10) * 0.5f - 2.0f, 0.0f});
    }
    scene.render("draw_calls");
    // Opaque, unlit and glass. The number of instances and materials does not matter.
    CHECK(scene.renderer.statistics().main_draw_calls == 3);
    CHECK(scene.renderer.statistics().shadow_draw_calls == 0);

    const auto light = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 5.0f}));
    scene.ecs()[light].assign<PointLight>();
    scene.ecs()[light].get<PointLight>()->casts_shadows = true;
    scene.render("draw_calls_with_shadow");
    CHECK(scene.renderer.statistics().shadow_draw_calls >= 1);
    CHECK(scene.renderer.statistics().shadow_draw_calls <= 6);

    // Behind the camera nothing is drawn, but shadows are independent of the camera
    scene.camera().set_position(Vec3f {0.0f, 0.0f, -10.0f});
    scene.render("culled");
    CHECK(scene.renderer.statistics().main_draw_calls == 0);
    // Nothing that casts a shadow has changed, so the shadow map of the last frame is kept
    CHECK(scene.renderer.statistics().shadow_draw_calls == 0);

    many.add(Vec3f {0.0f, 0.0f, 1.0f});
    scene.render("changed_behind_the_camera");
    CHECK(scene.renderer.statistics().main_draw_calls == 0);
    CHECK(scene.renderer.statistics().shadow_draw_calls >= 1);

    many.clear();
    scene.render("empty");
    CHECK(scene.renderer.statistics().shadow_draw_calls == 0);
}

void instances_follow_changes() {
    TestScene  scene;
    auto&      quads = scene.add_model(scene.quad(unlit(Vec3f {1.0f, 1.0f, 1.0f})));
    const auto left  = quads.add(Vec3f {-4.0f, 0.0f, 0.0f});
    const auto right = quads.add(Vec3f {4.0f, 0.0f, 0.0f});
    const auto x     = 4.0f / (10.0f * std::tan(30.0f * 3.14159265f / 180.0f) * WIDTH / HEIGHT);
    scene.render("instances");
    CHECK(scene.brightness(-x, 0.0f) > 700);
    CHECK(scene.brightness(x, 0.0f) > 700);
    CHECK(scene.brightness(0.0f, 0.0f) == 0);

    quads.set_visible(left, false);
    quads.set_transform(right, Vec3f {0.0f, 0.0f, 0.0f});
    scene.render("instances_changed");
    CHECK(scene.brightness(-x, 0.0f) == 0);
    CHECK(scene.brightness(x, 0.0f) == 0);
    CHECK(scene.brightness(0.0f, 0.0f) > 700);
}

void glass_does_not_depend_on_the_order() {
    std::array<int, 3> colors[2];
    for (int order = 0; order < 2; ++order) {
        TestScene  scene;
        const auto light = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 10.0f}));
        scene.ecs()[light].assign<DirectionalLight>();
        scene.ecs()[light].get<DirectionalLight>()->casts_shadows = false;

        const Vec3f big {3.0f, 3.0f, 1.0f};
        const Vec3f no_rotation {0.0f, 0.0f, 0.0f};
        scene.add_model(scene.quad(unlit(Vec3f {0.5f, 0.5f, 0.5f}))).add(Vec3f {0.0f, 0.0f, -2.0f}, no_rotation, big);
        auto& first  = scene.add_model(scene.quad(pbr(Vec3f {1.0f, 0.0f, 0.0f}, 0.6f)));
        auto& second = scene.add_model(scene.quad(pbr(Vec3f {0.0f, 0.0f, 1.0f}, 0.6f)));
        first.add(Vec3f {0.0f, 0.0f, order == 0 ? 0.0f : 1.0f});
        second.add(Vec3f {0.0f, 0.0f, order == 0 ? 1.0f : 0.0f});
        scene.render("glass_" + std::to_string(order));
        colors[order]     = scene.pixel(0.0f, 0.0f);

        const auto behind = scene.pixel(0.18f, 0.0f);    // only the wall
        CHECK(colors[order][1] < behind[1] - 20);        // red and blue glass absorb green
        CHECK(colors[order][1] > 20);                    // but the wall is still visible
    }
    CHECK(similar(colors[0], colors[1]));
}

/// A white wall at z = 0 with a small quad in front of it.
void add_wall_and_blocker(TestScene& scene) {
    const Vec3f no_rotation {0.0f, 0.0f, 0.0f};
    scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.8f, 0.8f}))).add(Vec3f {0.0f, 0.0f, 0.0f}, no_rotation, Vec3f {8.0f, 8.0f, 1.0f});
    // Seen from the side, so that the shadow is not hidden behind the quad
    scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.1f, 0.1f})), true, true).add(Vec3f {0.0f, 0.0f, 2.0f}, no_rotation, Vec3f {0.5f, 0.5f, 1.0f});
    scene.camera().set_look_at(Vec3f {8.0f, 0.0f, 8.0f}, Vec3f {0.0f, 0.0f, 0.0f});
}

/// Mesa's zink driver (used for tests without a GPU) reads bindless cube maps incorrectly as soon as the shader also
/// contains a bindless 2D texture, even if that is never read. So the final image can only be checked elsewhere.
bool cube_maps_are_broken() {
    const std::string renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    return renderer.find("zink") != std::string::npos;
}

/// Checks the content of the shadow cube map: the middle of the face that looks at the quad.
void check_cube_map(const PointLight& light) {
    const int          size = light.shadow_map()->resolution();
    std::vector<float> depth(static_cast<std::size_t>(size * size));
    constexpr int NEGATIVE_Z = 5;
    glGetTextureSubImage(light.shadow_map()->texture().id(), 0, 0, 0, NEGATIVE_Z, size, size, 1, GL_DEPTH_COMPONENT, GL_FLOAT, static_cast<GLsizei>(depth.size() * sizeof(float)), depth.data());
    // The light is at z = 6, the quad at z = 2 and the wall at z = 0
    CHECK(check::near(depth[static_cast<std::size_t>(size / 2 * size + size / 2)], 4.0f / light.radius, 1e-3f));
    CHECK(depth[static_cast<std::size_t>(size / 2 * size + size / 4)] > 6.0f / light.radius);
}

template<typename Light>
void check_shadow(const std::string& name) {
    TestScene scene;
    add_wall_and_blocker(scene);
    const auto id = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 6.0f}));
    scene.ecs()[id].assign<Light>();
    auto* light          = scene.ecs()[id].template get<Light>();
    light->casts_shadows = true;
    light->intensity     = 10.0f;
    scene.render(name);
    const int shadow = scene.brightness(0.0f, 0.0f);    // the middle of the wall
    const int lit    = scene.brightness(0.0f, 0.4f);
    std::cout << name << ": lit " << lit << ", shadow " << shadow << '\n';
    CHECK(scene.renderer.statistics().shadow_draw_calls >= 2);
    if constexpr (std::is_same_v<Light, PointLight>) {
        check_cube_map(*light);
        if (cube_maps_are_broken()) {
            std::cout << "point light: only the shadow map was checked, not the image\n";
            return;
        }
    }
    CHECK(lit > 2 * shadow);

    light->shadow_resolution = 512;    // replaces the shadow map
    scene.render(name + "_512");
    CHECK(scene.brightness(0.0f, 0.4f) > 2 * scene.brightness(0.0f, 0.0f));

    light->casts_shadows = false;
    scene.render(name + "_off");
    CHECK(scene.brightness(0.0f, 0.0f) > lit / 2);
    CHECK(scene.renderer.statistics().shadow_draw_calls == 0);
}

/// A quad at @p position that faces along @p normal.
Mat4f facing(const Vec3f& position, const Vec3f& normal, float scale) {
    const Vec3f side = (std::abs(normal[1]) > 0.9f ? Vec3f {1.0f, 0.0f, 0.0f} : Vec3f {0.0f, 1.0f, 0.0f}).cross(normal).normalised();
    const Vec3f up   = normal.cross(side);
    Mat4f       transform = Mat4f::eye();
    for (int row = 0; row < 3; ++row) {
        transform(row, 0) = side[row] * scale;
        transform(row, 1) = up[row] * scale;
        transform(row, 2) = normal[row];
        transform(row, 3) = position[row];
    }
    return transform;
}

/// A mirror in the middle of a room. Every wall has a color of its own and a white mark next to its middle, so that
/// swapped, turned or flipped sides of the cube map are found.
void mirrors_show_the_world_around_them() {
    TestScene   scene;
    const float SIZE = 6.0f;
    const std::array<Vec3f, 6> axes {{{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}}};
    const std::array<Vec3f, 6> colors {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, 0, 1}, {0, 1, 1}}};
    auto&                      marks = scene.add_model(scene.quad(unlit(Vec3f {1.0f, 1.0f, 1.0f})));
    const auto                 mark  = [&](std::size_t wall) { return axes[wall] * SIZE + axes[(wall + 2) % 6] * 2.5f; };
    for (std::size_t i = 0; i < axes.size(); ++i) {
        scene.add_model(scene.resources().get_model(std::string(F3D_TEST_ASSET_DIRECTORY) + "/quad.obj",
                                                    {{"Surface", scene.resources().add_material("wall" + std::to_string(i), unlit(colors[i]))}}))
            .add(facing(axes[i] * SIZE, -axes[i], SIZE));
        marks.add(facing(mark(i) - axes[i] * 0.1f, -axes[i], 0.8f));
    }

    auto metal = pbr(Vec3f {1.0f, 1.0f, 1.0f});
    metal->set_metallic(FloatComponent(1.0f));
    metal->set_roughness(FloatComponent(0.0f));
    const auto id = scene.ecs().spawn(true);
    scene.ecs()[id].assign<ModelComponent>(scene.resources().get_model(std::string(F3D_TEST_ASSET_DIRECTORY) + "/quad.obj",
                                                                       {{"Surface", scene.resources().add_material("mirror", std::move(metal))}}));
    scene.ecs()[id].assign<Instances>();
    scene.ecs()[id].assign<Reflection>(ReflectionSource::World);
    auto&      mirror    = *scene.ecs()[id].get<Instances>();
    const auto mirror_id = mirror.add(Vec3f {0.0f, 0.0f, 0.0f});

    // Turns the mirror so that the middle of the image shows what lies in a direction
    const auto look_through_mirror = [&](const Vec3f& target, std::size_t from, const std::string& name) {
        const Vec3f eye = axes[from] * 4.0f;
        scene.camera().set_look_at(eye, Vec3f {0.0f, 0.0f, 0.0f}, std::abs(axes[from][1]) > 0.9f ? Vec3f {0.0f, 0.0f, 1.0f} : Vec3f {0.0f, 1.0f, 0.0f});
        mirror.set_transform(mirror_id, facing(Vec3f {0.0f, 0.0f, 0.0f}, (target.normalised() + axes[from]).normalised(), 1.0f));
        scene.render(name);
        return scene.pixel(0.0f, 0.0f);
    };
    look_through_mirror(axes[0], 4, "mirror_first");
    CHECK(scene.renderer.statistics().reflection_draw_calls >= 6);
    if (cube_maps_are_broken()) {
        std::cout << "mirror: only the draw calls were checked, not the image\n";
        return;
    }
    for (std::size_t i = 0; i < axes.size(); ++i) {
        const std::size_t        from = (i + 4) % 6;    // from the side
        const std::string        name = "mirror_" + std::to_string(i);
        const std::array<int, 3> wall {int(colors[i][0] * 255), int(colors[i][1] * 255), int(colors[i][2] * 255)};
        CHECK(similar(look_through_mirror(axes[i], from, name), wall, 12));
        CHECK(similar(look_through_mirror(mark(i), from, name + "_mark"), {255, 255, 255}, 12));
        CHECK(similar(look_through_mirror(axes[i] * (2.0f * SIZE) - mark(i), from, name + "_opposite"), wall, 12));
    }

    // Changes arrive at once, or side by side if fewer sides are drawn per frame.
    marks.clear();
    CHECK(similar(look_through_mirror(mark(0), 4, "mirror_changed"), {255, 0, 0}, 12));
    scene.ecs()[id].get<Reflection>()->faces_per_frame = 1;
    marks.add(facing(mark(0) - axes[0] * 0.1f, -axes[0], 0.8f));
    int frames = 0;
    do {
        look_through_mirror(mark(0), 4, "mirror_changed_slowly");
        ++frames;
        CHECK(scene.renderer.statistics().reflection_draw_calls <= 6);    // of the 7 in the scene
    } while (!similar(scene.pixel(0.0f, 0.0f), {255, 255, 255}, 12) && frames < 20);
    CHECK(frames <= 6);
}

/// The camera looks into a mirror, which shows a second one, which shows a wall that only the second one can show there.
void mirrors_show_each_other() {
    TestScene scene;
    if (cube_maps_are_broken()) {
        return;
    }
    const auto add_mirror = [&](const std::string& name, const Vec3f& position, const Vec3f& normal) {
        auto metal = pbr(Vec3f {1.0f, 1.0f, 1.0f});
        metal->set_metallic(FloatComponent(1.0f));
        metal->set_roughness(FloatComponent(0.0f));
        const auto id = scene.ecs().spawn(true);
        scene.ecs()[id].assign<ModelComponent>(scene.resources().get_model(std::string(F3D_TEST_ASSET_DIRECTORY) + "/quad.obj",
                                                                           {{"Surface", scene.resources().add_material(name, std::move(metal))}}));
        scene.ecs()[id].assign<Instances>();
        scene.ecs()[id].get<Instances>()->add(facing(position, normal, 1.0f));
        scene.ecs()[id].assign<Reflection>(ReflectionSource::World);
    };
    add_mirror("first", Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 1.0f});
    add_mirror("second", Vec3f {0.0f, 0.0f, 5.0f}, Vec3f {1.0f, 0.0f, -1.0f}.normalised());
    const Mat4f wall  = facing(Vec3f {6.0f, 0.0f, 5.0f}, Vec3f {-1.0f, 0.0f, 0.0f}, 2.0f);
    auto&       red   = scene.add_model(scene.quad(unlit(Vec3f {1.0f, 0.0f, 0.0f})));
    auto&       green = scene.add_model(scene.quad(unlit(Vec3f {0.0f, 1.0f, 0.0f})));
    red.add(wall);
    scene.camera().set_look_at(Vec3f {0.0f, 0.0f, 3.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 1.0f, 0.0f});
    scene.render("mirrors_first");
    scene.render("mirrors_second");
    CHECK(similar(scene.pixel(0.0f, 0.0f), {255, 0, 0}, 20));

    // The first mirror still shows the last image of the second one.
    red.clear();
    green.add(wall);
    scene.render("mirrors_changed_first");
    CHECK(similar(scene.pixel(0.0f, 0.0f), {255, 0, 0}, 20));
    scene.render("mirrors_changed_second");
    CHECK(similar(scene.pixel(0.0f, 0.0f), {0, 255, 0}, 20));
}

/// Turns an entity into a quad that shows the image of a view. Returns its instances.
Instances& make_display(TestScene& scene, ecs::EntityID id, ecs::EntityID view, const Vec3f& position, const Vec3f& scale) {
    scene.ecs()[id].assign<ModelComponent>(scene.quad(unlit(Vec3f {1.0f, 0.0f, 1.0f})), false);
    scene.ecs()[id].assign<Instances>();
    scene.ecs()[id].get<Instances>()->add(position, Vec3f {0.0f, 0.0f, 0.0f}, scale);
    scene.ecs()[id].assign<Display>(view);
    return *scene.ecs()[id].get<Instances>();
}

void displays_show_what_their_camera_sees() {
    TestScene scene;
    // Far away from the main camera: red on the left, green on the right, blue above both
    const Vec3f far {500.0f, 0.0f, 0.0f};
    scene.add_model(scene.quad(unlit(Vec3f {1.0f, 0.0f, 0.0f}))).add(far + Vec3f {-2.0f, -1.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {2.0f, 2.0f, 1.0f});
    scene.add_model(scene.quad(unlit(Vec3f {0.0f, 1.0f, 0.0f}))).add(far + Vec3f {2.0f, -1.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {2.0f, 2.0f, 1.0f});
    scene.add_model(scene.quad(unlit(Vec3f {0.0f, 0.0f, 1.0f}))).add(far + Vec3f {0.0f, 3.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {4.0f, 2.0f, 1.0f});
    const auto camera = scene.spawn_with(Transformation(far + Vec3f {0.0f, 0.0f, 5.0f}));
    scene.ecs()[camera].assign<PerspectiveCamera>();
    scene.ecs()[camera].assign<View>(200, 200);
    const auto id      = scene.ecs().spawn(true);
    auto&      display = make_display(scene, id, camera, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {4.0f, 4.0f, 1.0f});
    scene.render("display");
    CHECK(similar(scene.pixel(-0.2f, -0.3f), {255, 0, 0}, 3));
    CHECK(similar(scene.pixel(0.2f, -0.3f), {0, 255, 0}, 3));
    CHECK(similar(scene.pixel(0.0f, 0.4f), {0, 0, 255}, 3));
    CHECK(scene.renderer.statistics().view_draw_calls == 3);
    CHECK(scene.renderer.statistics().main_draw_calls == 1);

    // Out of sight the image is not drawn.
    display.clear();
    display.add(Vec3f {0.0f, 0.0f, 50.0f});
    scene.render("display_out_of_sight");
    CHECK(scene.renderer.statistics().view_draw_calls == 0);
}

/// The camera of the display is the one of the window, so the display contains itself in its middle. Every frame adds a level.
void display_sees_itself_one_frame_later() {
    TestScene  scene;
    const auto camera = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 10.0f}));
    scene.ecs()[camera].assign<PerspectiveCamera>();
    scene.ecs()[camera].assign<View>(WIDTH, HEIGHT);
    const float half = 10.0f * std::tan(3.14159265f / 6.0f);    // of the height that the camera sees
    scene.add_model(scene.quad(unlit(Vec3f {1.0f, 1.0f, 1.0f}))).add(Vec3f {0.0f, 0.0f, -0.1f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {20.0f, 20.0f, 1.0f});
    make_display(scene, scene.ecs().spawn(true), camera, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {half * WIDTH / HEIGHT / 2, half / 2, 1.0f});
    for (int frame = 1; frame <= 3; ++frame) {
        scene.render("display_itself_" + std::to_string(frame));
        // The display covers half of the image in each direction, so the borders of the levels are at 1/2, 1/4, ...
        const float level = std::pow(0.5f, static_cast<float>(frame));
        CHECK(similar(scene.pixel(0.0f, 1.5f * level), {255, 255, 255}, 3));
        CHECK(similar(scene.pixel(0.0f, 0.5f * level), {0, 0, 0}, 3));
    }
}

/// Compares the image in a portal with the one of a camera at the other side.
void portals_look_like_openings() {
    TestScene   scene;
    const Vec3f position {1.5f, 1.0f, 6.0f};    // of the camera, not in front of the middle
    const Vec3f exit_position {300.0f, 20.0f, -7.0f};
    const Vec3f exit_rotation {0.0f, 50.0f, 0.0f};
    const Vec3f size {3.0f, 2.0f, 1.0f};    // half of the opening
    const auto  entrance = scene.ecs().spawn(true);
    const auto  exit     = scene.spawn_with(Transformation(exit_position, exit_rotation));
    scene.ecs()[entrance].assign<Transformation>();
    scene.ecs()[entrance].assign<Portal>(exit, Vec2f {2 * size[0], 2 * size[1]});
    scene.ecs()[entrance].assign<View>(900, 600);
    auto& opening = make_display(scene, entrance, entrance, Vec3f {0.0f, 0.0f, 0.0f}, size);

    // Quads of all colors in front of the exit, and one behind it that must not be visible
    const Mat4f in_front = Transformation(exit_position, exit_rotation).global_matrix();
    const auto  add      = [&](const Vec3f& color, const Vec3f& place, const Vec3f& scale) {
        scene.add_model(scene.quad(unlit(color)), true, true).add(in_front.matmul(Transformation(place, Vec3f {0.0f, 30.0f, 10.0f}, scale).global_matrix()));
    };
    for (int i = 0; i < 24; ++i) {
        const Vec3f color {float(i % 2), float(i / 2 % 2), i % 4 == 0 ? 1.0f : float(i / 4 % 2)};
        add(color, Vec3f {float(i % 6) * 2.5f - 6.0f, float(i / 6) * 2.5f - 4.0f, 4.0f + float(i % 5)}, Vec3f {1.0f, 0.8f, 1.0f});
    }
    auto& behind = scene.add_model(scene.quad(unlit(Vec3f {1.0f, 0.5f, 0.0f})), true, true);
    behind.add(in_front.matmul(Transformation(Vec3f {0.0f, 0.0f, -0.5f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {8.0f, 8.0f, 1.0f}).global_matrix()));

    const Vec3f turn {0.0f, 10.0f, 0.0f};
    scene.camera().set_position(position);
    scene.camera().set_rotation(turn);
    scene.render("portal");
    CHECK(scene.renderer.statistics().view_draw_calls > 0);
    const auto  through = scene.pixels();
    const Mat4f camera  = scene.camera().global_matrix();

    // The same camera on the other side, without the quad behind the exit
    opening.clear();
    behind.clear();
    scene.camera().set_from_matrix(in_front.matmul(Transformation(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 180.0f, 0.0f}).global_matrix()).matmul(camera));
    scene.ecs()[scene.camera_id()].get<PerspectiveCamera>()->set_perspective(60.0f, position[2] - 1.5f, 200.0f);
    scene.render("portal_direct");
    const auto& direct = scene.pixels();

    const Mat4f to_world = PerspectiveCamera().projection_matrix().matmul(camera.inverse()).inverse();
    int         inside    = 0;
    int         different = 0;
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            const Vec4f far      = to_world.matmul(Vec4f {(float(x) + 0.5f) / WIDTH * 2 - 1, (float(y) + 0.5f) / HEIGHT * 2 - 1, 1.0f, 1.0f});
            const Vec3f ray      = Vec3f {far[0], far[1], far[2]} / far[3] - position;
            const Vec3f hit      = position + ray * (-position[2] / ray[2]);
            if (std::abs(hit[0]) < size[0] - 0.05f && std::abs(hit[1]) < size[1] - 0.05f) {
                ++inside;
                // The image of the view has other pixels, so edges may be off by one.
                bool found = false;
                for (int i = 0; i < 9; ++i) {
                    const auto pixel = static_cast<std::size_t>((y * WIDTH + x) * 3);
                    const auto other = static_cast<std::size_t>(((y + i / 3 - 1) * WIDTH + x + i % 3 - 1) * 3);
                    bool       same  = true;
                    for (std::size_t channel = 0; channel < 3; ++channel) {
                        same = same && (through[pixel + channel] > 128) == (direct[other + channel] > 128);
                    }
                    found = found || same;
                }
                different += !found;
            }
        }
    }
    CHECK(inside > 20000);
    std::cout << "portal: " << different << " of " << inside << " pixels differ\n";
    CHECK(different < inside / 100);    // mixed colors on edges

    // From behind there is nothing to see.
    opening.add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, size);
    scene.camera().set_look_at(Vec3f {0.0f, 0.0f, -6.0f}, Vec3f {0.0f, 0.0f, 0.0f});
    scene.render("portal_behind");
    CHECK(scene.brightness(0.0f, 0.0f) == 0);
    CHECK(scene.renderer.statistics().view_draw_calls == 0);
}

/// The sky is above, the light of the ground comes from below.
void sky_reflection_needs_no_scene() {
    TestScene   scene;
    Environment environment;
    environment.sky_visible    = true;
    environment.cloud_cover    = 0.0f;
    environment.zenith_color   = Vec3f {0.0f, 0.0f, 1.0f};
    environment.horizon_color  = Vec3f {0.0f, 0.0f, 1.0f};
    environment.ambient_ground = Vec3f {1.0f, 0.0f, 0.0f};
    scene.renderer.set_environment(environment);
    auto metal = pbr(Vec3f {1.0f, 1.0f, 1.0f});
    metal->set_metallic(FloatComponent(1.0f));
    metal->set_roughness(FloatComponent(0.1f));
    const auto id = scene.ecs().spawn(true);
    scene.ecs()[id].assign<ModelComponent>(scene.quad(std::move(metal)));
    scene.ecs()[id].assign<Instances>();
    scene.ecs()[id].assign<Reflection>();
    auto&      mirror = *scene.ecs()[id].get<Instances>();
    const auto up     = mirror.add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {-45.0f, 0.0f, 0.0f});
    scene.render("sky_reflection_up");
    CHECK(scene.renderer.statistics().reflection_draw_calls == 0);
    if (cube_maps_are_broken()) {
        return;
    }
    const auto above = scene.pixel(0.0f, 0.0f);
    mirror.set_transform(up, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {45.0f, 0.0f, 0.0f});
    scene.render("sky_reflection_down");
    const auto below = scene.pixel(0.0f, 0.0f);
    CHECK(above[2] > 150 && above[0] < 60);
    CHECK(below[0] > 150 && below[2] < 60);
}

void textures_are_upright_and_srgb() {
    TestScene      scene;
    auto           material = std::make_unique<UnlitMaterial>();
    ColorComponent color;
    color.set_texture(scene.resources().get_texture(std::string(F3D_TEST_ASSET_DIRECTORY) + "/top_red_bottom_grey.ppm", ColorSpace::Srgb));
    material->set_color(color);
    scene.add_model(scene.quad(std::move(material))).add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {4.0f, 4.0f, 1.0f});
    scene.render("texture");
    CHECK(similar(scene.pixel(0.0f, 0.4f), {200, 0, 0}, 3));
    CHECK(similar(scene.pixel(0.0f, -0.4f), {128, 128, 128}, 3));
}

std::array<std::array<int, 3>, 3> render_stripes(const std::string& name, const std::array<std::string, 3>& textures) {
    TestScene            scene;
    ModelData::Overrides overrides;
    const char*          slots[] = {"A", "B", "C"};
    for (std::size_t i = 0; i < 3; ++i) {
        auto           material = std::make_unique<UnlitMaterial>();
        ColorComponent color;
        color.set_texture(scene.resources().get_texture(std::string(F3D_ASSET_DIRECTORY) + "/textures/" + textures[i], ColorSpace::Srgb));
        material->set_color(color);
        overrides[slots[i]] = scene.resources().add_material(textures[i], std::move(material));
    }
    scene.add_model(scene.resources().get_model(std::string(F3D_TEST_ASSET_DIRECTORY) + "/stripes.obj", overrides)).add(Vec3f {0.0f, 0.0f, 0.0f});
    scene.render(name);
    CHECK(scene.renderer.statistics().main_draw_calls == 1);
    return {scene.pixel(-0.4f, 0.0f), scene.pixel(0.0f, 0.0f), scene.pixel(0.4f, 0.0f)};
}

void many_textures_in_one_draw_call_stay_apart() {
    const std::array<std::string, 3> files {"brick_albedo.png", "wood_albedo.png", "metal_albedo.png"};
    const auto                       together = render_stripes("stripes", files);
    for (std::size_t i = 0; i < 3; ++i) {
        // The same stripe when the whole mesh uses a single texture
        const auto alone = render_stripes("stripes_" + std::to_string(i), {files[i], files[i], files[i]});
        CHECK(similar(together[i], alone[i], 1));
        CHECK(!similar(together[i], together[(i + 1) % 3], 10));
    }
}

void wireframe_draws_only_edges() {
    TestScene scene;
    scene.add_model(scene.quad(unlit(Vec3f {1.0f, 1.0f, 1.0f}))).add(Vec3f {0.0f, 0.0f, 7.0f});
    scene.render("filled");
    const int filled = scene.bright_pixels(0, 0, WIDTH, HEIGHT);
    CHECK(filled > 10000);

    scene.controller().wireframe = true;
    scene.renderer.draw_text({"X", Vec2f {4.0f, 4.0f}, 40.0f});
    scene.render("wireframe");
    const int edges = scene.bright_pixels(0, 0, WIDTH, HEIGHT);
    CHECK(edges > 200);
    CHECK(edges < filled / 5);
    CHECK(scene.bright_pixels(4, 4, 20, 40) > 60);    // text stays filled

    scene.controller().wireframe = false;
    scene.render("filled_again");
    CHECK(scene.bright_pixels(0, 0, WIDTH, HEIGHT) == filled);
}

/// A small quad close to a white wall. Light comes from everywhere or only from the camera.
int wall_next_to_quad(const std::string& name, bool with_quad, bool sunlight, float ambient_occlusion) {
    TestScene   scene;
    Environment environment;
    const float ambient                  = sunlight ? 0.0f : 0.5f;
    environment.ambient_sky              = Vec3f {ambient, ambient, ambient};
    environment.ambient_ground           = Vec3f {ambient, ambient, ambient};
    environment.ambient_occlusion        = ambient_occlusion;
    environment.ambient_occlusion_radius = 2.0f;
    scene.renderer.set_environment(environment);

    const Vec3f no_rotation {0.0f, 0.0f, 0.0f};
    scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.8f, 0.8f}))).add(Vec3f {0.0f, 0.0f, 0.0f}, no_rotation, Vec3f {12.0f, 12.0f, 1.0f});
    if (with_quad) {
        scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.1f, 0.1f}))).add(Vec3f {0.0f, 0.0f, 0.8f});
    }
    if (sunlight) {
        const auto light = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 10.0f}));
        scene.ecs()[light].assign<DirectionalLight>();
        scene.ecs()[light].get<DirectionalLight>()->casts_shadows = false;
    }
    scene.render(name);
    CHECK(scene.renderer.statistics().depth_draw_calls == (ambient_occlusion > 0.0f ? (with_quad ? 2 : 1) : 0));
    return scene.brightness(0.13f, 0.0f);
}

void ambient_occlusion_darkens_only_ambient_light() {
    const int without = wall_next_to_quad("occlusion_off", true, false, 0.0f);
    const int with    = wall_next_to_quad("occlusion_on", true, false, 1.0f);
    CHECK(with < without - 30);
    CHECK(with > without / 3);
    // A flat wall does not darken itself
    CHECK(std::abs(wall_next_to_quad("occlusion_flat", false, false, 1.0f) - without) <= 6);
    CHECK(wall_next_to_quad("occlusion_sunlight", true, true, 1.0f) == wall_next_to_quad("occlusion_sunlight_off", true, true, 0.0f));
}

/// The framebuffers share a depth texture that is replaced with the size. None of them may keep the old one.
void image_does_not_depend_on_previous_sizes() {
    TestScene   scene;
    Environment environment;
    environment.ambient_sky       = Vec3f {0.5f, 0.5f, 0.5f};
    environment.ambient_occlusion = 1.0f;
    scene.renderer.set_environment(environment);
    scene.renderer.set_antialiasing(true);
    const Vec3f no_rotation {0.0f, 0.0f, 0.0f};
    scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.8f, 0.8f}))).add(no_rotation, no_rotation, Vec3f {2.0f, 2.0f, 1.0f});
    scene.add_model(scene.quad(pbr(Vec3f {0.8f, 0.1f, 0.1f}))).add(Vec3f {0.0f, 0.0f, 0.8f});
    scene.add_model(scene.quad(pbr(Vec3f {0.1f, 0.1f, 0.8f}, 0.5f))).add(Vec3f {1.0f, 0.0f, 0.4f});
    scene.render("sizes_before");
    const auto with_occlusion = scene.pixels();
    scene.controller().ambient_occlusion = false;
    scene.render("sizes_before_without_occlusion");
    const auto without_occlusion = scene.pixels();
    CHECK(with_occlusion != without_occlusion);

    scene.renderer.set_render_scale(0.5f);
    scene.renderer.set_antialiasing(false);    // straight into the window
    scene.render("sizes_small");
    CHECK(scene.brightness(0.0f, 0.0f) > 100);

    scene.renderer.set_render_scale(1.0f);
    scene.renderer.set_antialiasing(true);
    scene.render("sizes_after_without_occlusion");
    CHECK(scene.pixels() == without_occlusion);
    scene.controller().ambient_occlusion = true;
    scene.render("sizes_after");
    CHECK(scene.pixels() == with_occlusion);
}

void text_appears_at_its_place_for_one_frame() {
    TestScene scene;
    // The second line starts below the first, the umlaut is a single character of two bytes.
    scene.renderer.draw_text({"I \xC3\x84I\nI", Vec2f {100.0f, 50.0f}, 40.0f});
    scene.render("text");
    CHECK(scene.bright_pixels(100, 50, 20, 40) > 40);
    CHECK(scene.bright_pixels(120, 50, 20, 40) == 0);
    CHECK(scene.bright_pixels(140, 50, 20, 40) > 40);
    CHECK(scene.bright_pixels(160, 50, 20, 40) > 40);
    CHECK(scene.bright_pixels(180, 50, 20, 40) == 0);
    CHECK(scene.bright_pixels(100, 90, 20, 40) == scene.bright_pixels(100, 50, 20, 40));
    CHECK(scene.bright_pixels(0, 0, WIDTH, 50) == 0);

    scene.render("text_gone");
    CHECK(scene.bright_pixels(0, 0, WIDTH, HEIGHT) == 0);
}

/// Glowing particles that stay where they are born, for one second.
ParticleSettings still_particles() {
    ParticleSettings settings;
    settings.rate               = 60.0f;
    settings.lifetime           = 1.0f;
    settings.lifetime_variation = 0.0f;
    settings.speed              = 0.0f;
    const Vec4f white {1.0f, 1.0f, 1.0f, 1.0f};
    settings.keys = {ParticleKey {0.0f, 2.0f, white}, ParticleKey {0.3f, 2.0f, white}, ParticleKey {0.6f, 2.0f, white}, ParticleKey {1.0f, 2.0f, white}};
    return settings;
}

void particles_live_as_long_as_they_should() {
    TestScene  scene;
    const auto emitter = scene.spawn_with(Transformation());
    scene.ecs()[emitter].assign<ParticleEmitter>(still_particles());
    scene.renderer.set_time(5.0);
    scene.render("particles_start");
    CHECK(scene.brightness(0.0f, 0.0f) == 0);

    scene.renderer.set_time(5.5);
    scene.render("particles");
    CHECK(scene.brightness(0.0f, 0.0f) > 500);
    CHECK(scene.brightness(0.9f, 0.9f) == 0);

    scene.ecs()[emitter].get<ParticleEmitter>()->enabled = false;
    scene.renderer.set_time(6.0);
    scene.render("particles_last");
    CHECK(scene.brightness(0.0f, 0.0f) > 500);    // the existing ones live on
    scene.renderer.set_time(6.6);
    scene.render("particles_gone");
    CHECK(scene.brightness(0.0f, 0.0f) == 0);
}

void particles_move_with_their_speed() {
    TestScene        scene;
    ParticleSettings settings = still_particles();
    settings.rate             = 1000.0f;
    settings.speed            = 4.0f;
    settings.speed_variation  = 0.0f;
    settings.spread_deg       = 0.0f;
    settings.direction        = Vec3f {1.0f, 0.0f, 0.0f};
    for (ParticleKey& key : settings.keys) {
        key.size = 0.5f;
    }
    scene.ecs()[scene.spawn_with(Transformation())].assign<ParticleEmitter>(settings);
    scene.renderer.set_time(0.0);
    scene.render("particles_moving_start");
    scene.renderer.set_time(0.5);
    scene.render("particles_moving");
    CHECK(scene.brightness(0.05f, 0.0f) > 300);    // the row starts at the emitter and has reached x = 2
    CHECK(scene.brightness(0.15f, 0.0f) > 300);
    CHECK(scene.brightness(-0.15f, 0.0f) == 0);
    CHECK(scene.brightness(0.6f, 0.0f) == 0);
}

void fire_burns_upwards() {
    TestScene  scene;
    const auto id = scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, 0.0f}));
    scene.ecs()[id].assign<Fire>();
    scene.render("fire");
    const auto color = scene.pixel(0.0f, 0.06f);
    CHECK(color[0] > 150 && color[0] > color[2] + 60);
    CHECK(scene.brightness(0.0f, -0.05f) == 0);
    CHECK(scene.brightness(0.3f, 0.06f) == 0);

    scene.ecs()[id].get<Fire>()->enabled = false;
    scene.render("fire_out");
    CHECK(scene.brightness(0.0f, 0.06f) == 0);
}

void fire_spreads_over_a_burning_object() {
    TestScene scene;
    Environment environment;
    environment.ambient_sky    = Vec3f {0.5f, 0.5f, 0.5f};
    environment.ambient_ground = Vec3f {0.5f, 0.5f, 0.5f};
    scene.renderer.set_environment(environment);
    const auto id = scene.ecs().spawn(true);
    scene.ecs()[id].assign<ModelComponent>(scene.quad(pbr(Vec3f {0.8f, 0.8f, 0.8f})));
    scene.ecs()[id].assign<Instances>();
    scene.ecs()[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {3.0f, 3.0f, 1.0f});
    scene.ecs()[id].assign<Burning>();
    auto* burning         = scene.ecs()[id].get<Burning>();
    burning->start        = Vec3f {-1.0f, 0.0f, 0.0f};    // the left edge
    burning->flame_height = 0.5f;
    burning->amount       = 0.0f;
    scene.render("burning_not_yet");
    const int right = scene.brightness(0.25f, 0.0f);
    CHECK(right > 300);
    CHECK(burning->flames().empty());

    burning->amount    = 0.4f;
    burning->intensity = 0.0f;    // only the charred surface
    scene.render("burning_left");
    const std::size_t some = burning->flames().size();
    CHECK(some > 0);
    CHECK(scene.brightness(0.25f, 0.0f) == right);
    CHECK(scene.pixel(-0.25f, 0.0f)[2] < 130);

    burning->amount = 1.0f;
    scene.render("burning");
    CHECK(burning->flames().size() > some);
    for (const Flame& flame : burning->flames()) {
        CHECK(std::abs(flame.position[0]) < 3.1f && std::abs(flame.position[1]) < 3.3f);
    }

    // With a duration the system spreads it.
    burning->amount   = 0.0f;
    burning->duration = 2.0f;
    scene.ecs().create_system<BurningSystem>();
    scene.ecs().process(1.0);
    CHECK(std::abs(burning->amount - 0.5f) < 1e-4f);
}

void holograms_build_up_from_below() {
    TestScene scene;
    auto      material = std::make_unique<HologramMaterial>();
    material->set_flicker(0.0f);
    material->set_glitch(0.0f);
    auto&      holograms = scene.add_model(scene.quad(std::move(material)), false);
    const auto id        = holograms.add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {3.0f, 3.0f, 1.0f});
    scene.render("hologram");
    for (const float y : {-0.2f, 0.2f}) {
        CHECK(scene.pixel(0.0f, y)[2] > 40 && scene.pixel(0.0f, y)[2] > scene.pixel(0.0f, y)[0]);
    }
    holograms.set_custom(id, Vec4f {0.5f, 0.0f, 0.0f, 0.0f});
    scene.render("hologram_half");
    CHECK(scene.brightness(0.0f, 0.2f) == 0);
    CHECK(scene.brightness(0.0f, -0.2f) > 0);

    holograms.set_custom(id, Vec4f {1.0f, 0.0f, 0.0f, 0.0f});
    scene.render("hologram_missing");
    CHECK(scene.brightness(0.0f, -0.2f) == 0);
}

void shields_show_cuts_and_hits() {
    TestScene  scene;
    const auto id = scene.ecs().spawn(true);
    scene.ecs()[id].assign<ModelComponent>(scene.quad(std::make_unique<ShieldMaterial>()), false, true);
    scene.ecs()[id].assign<Instances>();
    scene.ecs()[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {3.0f, 3.0f, 1.0f});
    scene.ecs()[id].assign<ShieldHits>();
    auto&       walls = scene.add_model(scene.quad(unlit(Vec3f {0.0f, 0.0f, 0.0f})));
    const Vec3f no_rotation {0.0f, 0.0f, 0.0f};
    const Vec3f size {8.0f, 8.0f, 1.0f};
    const auto  wall = walls.add(Vec3f {0.0f, 0.0f, -3.0f}, no_rotation, size);
    scene.render("shield");
    const int calm = scene.brightness(0.1f, 0.05f);

    walls.set_transform(wall, Vec3f {0.0f, 0.0f, -0.01f}, no_rotation, size);
    scene.render("shield_cut");
    CHECK(scene.brightness(0.1f, 0.05f) > calm + 200);

    walls.set_transform(wall, Vec3f {0.0f, 0.0f, 1.0f}, no_rotation, size);
    scene.render("shield_hidden");
    CHECK(scene.brightness(0.1f, 0.05f) == 0);

    walls.set_transform(wall, Vec3f {0.0f, 0.0f, -3.0f}, no_rotation, size);
    scene.ecs()[id].get<ShieldHits>()->add(Vec3f {0.0f, 0.0f, 0.0f});
    scene.render("shield_hit");
    CHECK(scene.brightness(0.0f, 0.0f) > calm + 200);

    scene.ecs()[id].get<ShieldHits>()->advance(ShieldHits::LIFETIME);
    scene.render("shield_calm_again");
    CHECK(scene.brightness(0.1f, 0.05f) == calm);
}

/// Colors of a quad and its dark surroundings
void only_bright_parts_glow() {
    TestScene  scene;
    const auto edge = [&](const Vec3f& color, float bloom, const std::string& name) {
        Environment environment;
        environment.bloom = bloom;
        scene.renderer.set_environment(environment);
        const auto id = scene.ecs().spawn(true);
        scene.ecs()[id].assign<ModelComponent>(scene.quad(unlit(color)));
        scene.ecs()[id].assign<Instances>();
        scene.ecs()[id].get<Instances>()->add(Vec3f {0.0f, 0.0f, 0.0f});
        scene.render(name);
        scene.ecs()[id].destroy();
        return std::array<int, 2> {scene.brightness(0.3f, 0.0f), scene.brightness(0.95f, 0.95f)};
    };
    const auto off    = edge(Vec3f {8.0f, 8.0f, 8.0f}, 0.0f, "bloom_off");
    const auto bright = edge(Vec3f {8.0f, 8.0f, 8.0f}, 0.5f, "bloom_bright");
    const auto dark   = edge(Vec3f {0.3f, 0.3f, 0.3f}, 0.5f, "bloom_dark");
    CHECK(off[0] == 0);
    CHECK(bright[0] > 60);
    CHECK(bright[1] < bright[0]);
    CHECK(dark[0] == 0);
}

void walls_hide_particles_and_jets() {
    TestScene scene;
    scene.ecs()[scene.spawn_with(Transformation(Vec3f {0.0f, 0.0f, -2.0f}))].assign<ParticleEmitter>(still_particles());
    const auto jet = scene.spawn_with(Transformation(Vec3f {-1.0f, 0.0f, -2.0f}, Vec3f {0.0f, 90.0f, 0.0f}));
    scene.ecs()[jet].assign<JetFlame>();
    scene.ecs()[scene.spawn_with(Transformation(Vec3f {0.0f, -0.5f, -2.0f}))].assign<Fire>();
    auto&      walls = scene.add_model(scene.quad(unlit(Vec3f {0.0f, 0.0f, 0.0f})));
    const auto wall  = walls.add(Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {8.0f, 8.0f, 1.0f});
    scene.renderer.set_time(0.0);
    scene.render("particles_hidden_start");
    scene.renderer.set_time(0.5);
    scene.render("particles_hidden");
    CHECK(scene.brightness(0.0f, 0.0f) == 0);
    walls.set_transform(wall, Vec3f {0.0f, 0.0f, -6.0f}, Vec3f {0.0f, 0.0f, 0.0f}, Vec3f {8.0f, 8.0f, 1.0f});
    scene.render("particles_visible");
    CHECK(scene.brightness(0.0f, 0.0f) > 500);
}

void profile_lists_passes_and_shaders() {
    TestScene scene;
    auto&     quads = scene.add_model(scene.quad(pbr(Vec3f {1.0f, 1.0f, 1.0f})));
    quads.add(Vec3f {0.0f, 0.0f, 0.0f});
    quads.add(Vec3f {1.0f, 0.0f, 0.0f});
    scene.render("profile_off");
    CHECK(scene.renderer.profile().empty());

    scene.controller().show_profile = true;
    const auto start = std::chrono::steady_clock::now();
    while (scene.renderer.profile().empty() && std::chrono::steady_clock::now() - start < std::chrono::seconds(10)) {
        scene.render("profile");
    }
    const auto& entries = scene.renderer.profile();
    const auto  find    = [&entries](const std::string& name) {
        return std::find_if(entries.begin(), entries.end(), [&name](const ProfileEntry& entry) { return entry.name == name; });
    };
    CHECK(!entries.empty());
    if (entries.empty()) {
        return;
    }
    CHECK(entries.front().name == "Frame");
    CHECK(entries.front().gpu_milliseconds > 0.0);
    CHECK(entries.front().cpu_milliseconds > 0.0);
    const auto pass   = find("Opaque");
    const auto shader = find("PBR");
    CHECK(pass != entries.end() && shader == pass + 1);
    if (shader != entries.end()) {
        CHECK(shader->depth == 2);
        CHECK(check::near(static_cast<float>(shader->draw_calls), 1.0f, 1e-3f));
        CHECK(check::near(static_cast<float>(shader->triangles), 4.0f, 1e-3f));
        CHECK(shader->gpu_milliseconds <= entries.front().gpu_milliseconds);
    }

    scene.controller().show_profile = false;
    scene.render("profile_off_again");
    CHECK(scene.renderer.profile().empty());
}

}    // namespace

int main() {
    if (!TestScene().ready()) {
        return check::SKIPPED;
    }
    unlit_colors_reach_the_screen_unchanged();
    nothing_remains_of_the_previous_frame();
    draw_calls_match_the_design();
    instances_follow_changes();
    glass_does_not_depend_on_the_order();
    check_shadow<DirectionalLight>("shadow_directional");
    check_shadow<SpotLight>("shadow_spot");
    check_shadow<PointLight>("shadow_point");
    mirrors_show_the_world_around_them();
    mirrors_show_each_other();
    sky_reflection_needs_no_scene();
    displays_show_what_their_camera_sees();
    display_sees_itself_one_frame_later();
    portals_look_like_openings();
    textures_are_upright_and_srgb();
    many_textures_in_one_draw_call_stay_apart();
    wireframe_draws_only_edges();
    text_appears_at_its_place_for_one_frame();
    ambient_occlusion_darkens_only_ambient_light();
    image_does_not_depend_on_previous_sizes();
    particles_live_as_long_as_they_should();
    particles_move_with_their_speed();
    fire_burns_upwards();
    fire_spreads_over_a_burning_object();
    holograms_build_up_from_below();
    shields_show_cuts_and_hits();
    only_bright_parts_glow();
    walls_hide_particles_and_jets();
    profile_lists_passes_and_shaders();
    return check::result();
}
