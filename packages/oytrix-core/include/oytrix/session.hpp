#pragma once

#include "oytrix/matrix.hpp"
#include <filesystem>

namespace oytrix {
	void saveSession(
		const std::filesystem::path& path,
		const Session& session
	);
	Session loadSession(
		const std::filesystem::path& path
	);
}
