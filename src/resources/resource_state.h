#pragma once

/**
 * @brief How far a resource is loaded. Also used to say how far it should be loaded.
 *
 * Failed resources stay failed, the reason is in the log. A resource that is on the GPU already stays there
 * if only its RAM data cannot be read again. It is read again after all RAM requests were released.
 */
enum class ResourceState { Drive, Ram, Gpu, Failed };
