#pragma once

#include <functional>
#include <string>

bool showVideo(std::string const& path, int skipTime, std::function<void()> done);
