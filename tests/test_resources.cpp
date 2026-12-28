#include "check.h"
#include "core/window.h"
#include "material/material_manager.h"
#include "material/pbr_material.h"
#include "material/unlit_material.h"
#include "resources/resource_manager.h"
#include "test_window.h"

#include <chrono>
#include <filesystem>
#include <string>
#include <thread>

namespace {

const std::string ASSETS = F3D_TEST_ASSET_DIRECTORY;

/// Runs enough frames to free chains of unused resources.
void collect_garbage(ResourceManager& resources) {
    for (int i = 0; i < 10; ++i) {
        resources.update();
    }
}

/// Like finish_loading(), but gives up after a while.
bool stops_loading(ResourceManager& resources) {
    for (int i = 0; i < 500; ++i) {
        resources.update();
        if (!resources.is_loading()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

void same_file_gives_the_same_resource(ResourceManager& resources) {
    const auto blue  = resources.get_material("slots.mtl", "Glass");
    const auto a     = resources.get_model("slots.obj");
    const auto b     = resources.get_model(ASSETS + "/../assets/slots.obj");
    const auto other = resources.get_model("slots.obj", {{"Red", blue}});
    CHECK(a == b);
    CHECK(a != other);
    CHECK(a->mesh() == other->mesh());
}

void models_need_one_draw_group_per_shader(ResourceManager& resources) {
    const auto model = resources.get_model("slots.obj");
    CHECK(model->state() == ResourceState::Drive);
    resources.finish_loading();
    CHECK(model->state() == ResourceState::Gpu);

    // Red, Green and Unknown share a group although their triangles are not neighbours in the file
    const auto& groups = model->groups();
    CHECK(groups.size() == 3);
    CHECK(groups[0].group == ShaderGroup::OpaquePbr);
    CHECK(groups[0].range.index_count == 15);
    CHECK(groups[1].group == ShaderGroup::Unlit);
    CHECK(groups[2].group == ShaderGroup::Transparent);
    CHECK(model->mesh()->geometry() == nullptr);    // freed after the upload
}

void geometry_stays_in_ram_on_request(ResourceManager& resources) {
    const auto model = resources.get_model("slots.obj");
    resources.finish_loading();
    CHECK(model->mesh()->geometry() == nullptr);
    {
        const auto collision_mesh = resources.get_mesh("slots.obj", ResourceState::Ram);
        resources.finish_loading();
        CHECK(collision_mesh->geometry() != nullptr);
        CHECK(model->state() == ResourceState::Gpu);
        CHECK(!model->groups().empty());
    }
    collect_garbage(resources);
    CHECK(model->mesh()->geometry() == nullptr);
}

void mtl_values_are_converted(ResourceManager& resources) {
    const auto textured = resources.get_material("slots.mtl", "Textured");
    const auto green    = resources.get_material("slots.mtl", "Green");
    const auto sign     = resources.get_material("slots.mtl", "Sign");
    resources.finish_loading();
    CHECK(textured->state() == ResourceState::Gpu);

    const auto& pbr = static_cast<const PbrMaterial&>(*textured->material());
    CHECK(pbr.base_color().texture()->color_space() == ColorSpace::Srgb);
    CHECK(pbr.normal_map()->color_space() == ColorSpace::Linear);
    CHECK(pbr.base_color().texture()->gpu_handle() != 0);
    CHECK(pbr.transmission().inverted());
    CHECK(pbr.is_transparent());

    CHECK(static_cast<const PbrMaterial&>(*green->material()).metallic().value() == 1.0f);
    CHECK(sign->material()->type() == MaterialType::Unlit);
}

void failures_are_reported(ResourceManager& resources) {
    const auto missing  = resources.get_model("does_not_exist.obj");
    const auto broken   = resources.get_model("broken.obj");
    const auto material = resources.get_material("slots.mtl", "Nothing");
    const auto texture  = resources.get_texture("does_not_exist.png", ColorSpace::Srgb);
    // A failed material must not prevent the model from being drawn
    const auto model = resources.get_model("slots.obj", {{"Red", material}});
    resources.finish_loading();
    CHECK(missing->state() == ResourceState::Failed);
    CHECK(broken->state() == ResourceState::Failed);
    CHECK(material->state() == ResourceState::Failed);
    CHECK(texture->state() == ResourceState::Failed);
    CHECK(model->state() == ResourceState::Gpu);
}

void changed_materials_reach_the_model(ResourceManager& resources) {
    auto  created  = std::make_unique<PbrMaterial>();
    auto* material = created.get();
    auto  handle   = resources.add_material("Changing", std::move(created));
    auto  model    = resources.get_model("quad.obj", {{"Surface", handle}});
    resources.finish_loading();
    CHECK(model->has_group(ShaderGroup::OpaquePbr));

    material->set_transmission(FloatComponent(0.5f));
    collect_garbage(resources);
    CHECK(model->has_group(ShaderGroup::Transparent));
    CHECK(!model->has_group(ShaderGroup::OpaquePbr));

    ColorComponent color;
    color.set_texture(resources.get_texture("../../assets/textures/wood_albedo.png", ColorSpace::Srgb, ResourceState::Drive));
    material->set_base_color(color);
    CHECK(material->base_color().texture()->gpu_handle() == 0);
    resources.finish_loading();
    collect_garbage(resources);
    CHECK(material->base_color().texture()->gpu_handle() != 0);
}

/// The file of a loaded mesh disappears, then somebody asks for its triangles.
void a_failed_reload_keeps_the_gpu_data(ResourceManager& resources) {
    namespace fs        = std::filesystem;
    const fs::path file = fs::temp_directory_path() / "f3d_test_reload.obj";
    fs::copy_file(ASSETS + "/quad.obj", file, fs::copy_options::overwrite_existing);
    const auto model = resources.get_model(file.string());
    resources.finish_loading();
    CHECK(model->state() == ResourceState::Gpu);

    fs::remove(file);
    {
        const auto triangles = model->mesh().with_state(ResourceState::Ram);
        CHECK(stops_loading(resources));
        CHECK(triangles->geometry() == nullptr);
        CHECK(model->state() == ResourceState::Gpu);
        CHECK(model->mesh()->state() == ResourceState::Gpu);
    }
    collect_garbage(resources);

    // A new request tries again
    fs::copy_file(ASSETS + "/quad.obj", file);
    const auto triangles = model->mesh().with_state(ResourceState::Ram);
    CHECK(stops_loading(resources));
    CHECK(triangles->geometry() != nullptr);
    fs::remove(file);
}

void a_cancelled_upload_releases_its_dependencies(ResourceManager& resources) {
    collect_garbage(resources);
    auto model = resources.get_model("slots.obj");
    resources.update();    // the model has requested its mesh now, but the mesh is not loaded yet
    CHECK(model->state() != ResourceState::Gpu);
    const auto reference = model.with_state(ResourceState::Drive);
    model.reset();
    resources.finish_loading();
    collect_garbage(resources);
    CHECK(reference->state() != ResourceState::Gpu);
    CHECK(reference->mesh()->state() == ResourceState::Drive);

    // The model can still be loaded later
    model = reference.with_state(ResourceState::Gpu);
    resources.finish_loading();
    CHECK(model->state() == ResourceState::Gpu);
}

void unused_resources_are_freed(ResourceManager& resources) {
    collect_garbage(resources);
    CHECK(resources.resource_count() == 0);
    {
        const auto model = resources.get_model("slots.obj");
        resources.finish_loading();
        CHECK(resources.resource_count() > 1);
    }
    collect_garbage(resources);
    CHECK(resources.resource_count() == 0);
}

void handles_may_be_dropped_while_loading(ResourceManager& resources) {
    for (int i = 0; i < 200; ++i) {
        auto model = resources.get_model(i % 2 == 0 ? "slots.obj" : "quad.obj");
        auto wood  = resources.get_material("slots.mtl", i % 3 == 0 ? "Red" : "Glass");
        resources.update();
        model.reset();
        resources.update();
    }
    resources.finish_loading();
    collect_garbage(resources);
    CHECK(resources.resource_count() == 0);
}

}    // namespace

int main() {
    const auto window = Window::create(test_window_settings());
    if (!window) {
        return check::SKIPPED;
    }
    MaterialManager materials;
    {
        ResourceManager resources(materials, ASSETS);
        same_file_gives_the_same_resource(resources);
        models_need_one_draw_group_per_shader(resources);
        geometry_stays_in_ram_on_request(resources);
        mtl_values_are_converted(resources);
        failures_are_reported(resources);
        changed_materials_reach_the_model(resources);
        a_failed_reload_keeps_the_gpu_data(resources);
        a_cancelled_upload_releases_its_dependencies(resources);
        unused_resources_are_freed(resources);
        handles_may_be_dropped_while_loading(resources);
    }
    {
        // Destroying the manager in the middle of loading, with a handle that outlives it
        ResourceHandle<ModelData> survivor;
        {
            ResourceManager resources(materials, ASSETS);
            survivor = resources.get_model("slots.obj");
            resources.update();
        }
        CHECK(survivor->state() != ResourceState::Gpu);
    }
    return check::result();
}
