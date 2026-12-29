#include "gpu_float_component.h"

#include "../material/float_component.h"

GpuFloatComponent::GpuFloatComponent(const FloatComponent& component)
    : texture(component.texture() ? component.texture()->gpu_handle() : 0)
    , value(component.value())
    , inverted(component.inverted() ? 1u : 0u) {}
