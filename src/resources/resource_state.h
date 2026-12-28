#pragma once

/**
 * @brief How far a resource is loaded. Also used to say how far it should be loaded.
 *
 * Failed resources stay failed, the reason is in the log.
 */
enum class ResourceState { Drive, Ram, Gpu, Failed };
