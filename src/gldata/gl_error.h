#pragma once

/// Logs all pending OpenGL errors together with the place that noticed them.
void gl_error_check(const char* function, const char* file, int line);

#define GL_ERROR_CHECK() gl_error_check(__func__, __FILE__, __LINE__)
