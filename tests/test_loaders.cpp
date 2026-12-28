#include "check.h"
#include "resources/mtl_section.h"
#include "resources/obj_loader.h"

#include <stdexcept>
#include <string>

namespace {

const std::string ASSETS = F3D_TEST_ASSET_DIRECTORY;

void              obj_materials_become_slots() {
    const MeshGeometry mesh = ObjLoader().load(ASSETS + "/slots.obj");
    CHECK((mesh.slot_names == std::vector<std::string> {"Red", "Glass", "Sign", "Green", "Unknown"}));
    CHECK(mesh.material_files.size() == 2);
    CHECK(mesh.slot_indices[0].size() == 9);    // a quad and a triangle
    CHECK(mesh.slot_indices[1].size() == 3);

    for (std::uint32_t slot = 0; slot < mesh.slot_indices.size(); ++slot) {
        for (const std::uint32_t index : mesh.slot_indices[slot]) {
            CHECK(mesh.slots[index] == slot);
        }
    }
    // Negative indices count from the end
    CHECK(mesh.positions[mesh.slot_indices[1][2]] == (Vec3f {1.0f, 1.0f, 0.0f}));
}

void only_missing_normals_are_computed() {
    const MeshGeometry mesh = ObjLoader().load(ASSETS + "/slots.obj");
    for (const Vec3f& normal : mesh.normals) {
        CHECK(check::near(normal[2], 1.0f));
    }
}

void broken_files_throw() {
    for (const char* file : {"/broken.obj", "/does_not_exist.obj", "/slots.mtl"}) {
        bool thrown = false;
        try {
            ObjLoader().load(ASSETS + file);
        } catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
    }
}

void mtl_options_are_skipped() {
    const auto section = MtlSection::read(ASSETS + "/slots.mtl", "Textured");
    CHECK(section.has_value());
    CHECK(section->texture("map_Kd") == "../../assets/textures/wood_albedo.png");
    CHECK(section->texture("bump") == "../../assets/textures/wood_normal.png");
    CHECK(!section->texture("map_Ke"));
    CHECK(!section->number("d"));
    CHECK(!MtlSection::read(ASSETS + "/slots.mtl", "Nothing"));
    CHECK(MtlSection::read(ASSETS + "/slots.mtl", "Glass")->number("d") == 0.25f);
}

}    // namespace

int main() {
    obj_materials_become_slots();
    only_missing_normals_are_computed();
    broken_files_throw();
    mtl_options_are_skipped();
    return check::result();
}
