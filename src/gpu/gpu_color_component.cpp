#include "gpu_color_component.h"

#include "../material/color_component.h"

GpuColorComponent::GpuColorComponent(const ColorComponent& component)
    : color {component.color()[0], component.color()[1], component.color()[2]}
    , texture(component.texture() ? component.texture()->gpu_handle() : 0) {}
