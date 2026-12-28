#pragma once

#include <string>

/// Saves the image in the window as a PPM file. Returns false if the file cannot be written.
bool save_screenshot(const std::string& file, int width, int height);
