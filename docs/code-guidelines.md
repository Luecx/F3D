# Code guidelines

## Names and format

- Classes `PascalCase`, functions and variables `snake_case`, private members `name_`, constants `UPPER_CASE`.
- Files `snake_case`, one class per file.
- Renderers are called `RendererSky` and lie in `rendering/sky` together with their shaders. What several renderers use lies in `rendering/common`.
- Format with the `.clang-format` in the repository.

## Ownership

- `unique_ptr` for ownership, `shared_ptr` only for real sharing. Raw pointers and references never own anything.
- What the constructor acquires is released by the destructor.
- Resources are only held through `ResourceHandle`.

## Classes

- One class, one job. Loading, holding and drawing are separate.
- Inheritance only for things that can replace each other, otherwise composition.
- Dependencies come in through the constructor. No singletons.
- ECS components hold data, logic lives in systems. Exceptions: `Instances` owns its instance buffer, a light its shadow map, a `Reflection` its cube map, a `View` its images, a `ParticleEmitter` its particles.
- Instances only change through functions such as `set_transform()`. A mutable reference would hide the change from the renderer.

## OpenGL and threads

- `gl*` only in `gldata`, and only on the render thread. Entities with an instance buffer are destroyed there, too.
- A renderer gets the framebuffer it draws into as the last argument of `render()` and binds it itself. Nothing relies on what was bound before.
- Framebuffers that several renderers use are members of `RendererMaster`, all others belong to their renderer.
- A renderer may be called several times per frame for images of different sizes, so its framebuffers come from an `FBOPool`.
- A shader never reads the image it draws to. A `View` that sees itself shows its last image there.
- Only one `RendererMaster` at a time. Everything that uses OpenGL is destroyed before it.
- C++ structs for the GPU have a `static_assert` for size and offsets, `test_gpu_layout` compares them with GLSL.
- Textures of materials are only read through `sample_texture()` in `bindless.glsl`, because several materials share a draw call.

## Errors and quality

- Loading errors are logged and reported as state. `assert` catches programming errors.
- Comments explain why. Public classes have a short Doxygen block.
- Every commit builds without new warnings.
- Old code lives in the git history, not in folders like `src_`.
