// Has to be the first include, because extensions must be enabled before any other code.
//
// One draw call contains several materials, so neighbouring pixels may read different textures.
// GL_ARB_bindless_texture alone does not allow that. sample_texture() is the only place that knows
// how the different drivers handle it.

#extension GL_ARB_bindless_texture : require

#if defined(GL_NV_gpu_shader5)
#extension GL_NV_gpu_shader5 : require
#elif defined(GL_EXT_nonuniform_qualifier)
#extension GL_EXT_nonuniform_qualifier : require
#elif defined(GL_ARB_shader_ballot)
#extension GL_ARB_shader_ballot : require
#endif

bool has_texture(uvec2 handle) {
    return any(notEqual(handle, uvec2(0)));
}

vec4 sample_texture(uvec2 handle, vec2 uv) {
#if defined(GL_NV_gpu_shader5)
    // NVIDIA: different handles are explicitly allowed
    return texture(sampler2D(handle), uv);
#elif defined(GL_EXT_nonuniform_qualifier)
    // AMD: the compiler needs to know about it
    return texture(sampler2D(nonuniformEXT(handle)), uv);
#elif defined(GL_ARB_shader_ballot)
    // Others: go through the handles one by one. The derivatives have to be taken outside the loop.
    vec2 dx = dFdx(uv);
    vec2 dy = dFdy(uv);
    while (true) {
        uvec2 current = readFirstInvocationARB(handle);
        if (all(equal(current, handle))) {
            return textureGrad(sampler2D(current), uv, dx, dy);
        }
    }
#else
    return texture(sampler2D(handle), uv);
#endif
}

// For branches and loops, where the driver cannot compute the derivatives itself.
vec4 sample_texture_grad(uvec2 handle, vec2 uv, vec2 dx, vec2 dy) {
#if defined(GL_NV_gpu_shader5)
    return textureGrad(sampler2D(handle), uv, dx, dy);
#elif defined(GL_EXT_nonuniform_qualifier)
    return textureGrad(sampler2D(nonuniformEXT(handle)), uv, dx, dy);
#elif defined(GL_ARB_shader_ballot)
    while (true) {
        uvec2 current = readFirstInvocationARB(handle);
        if (all(equal(current, handle))) {
            return textureGrad(sampler2D(current), uv, dx, dy);
        }
    }
#else
    return textureGrad(sampler2D(handle), uv, dx, dy);
#endif
}
