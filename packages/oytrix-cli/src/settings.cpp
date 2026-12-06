#include "settings.hpp"
#include <cstdlib>
#include <stdexcept>

namespace fs = std::filesystem;

std::filesystem::path getSettingsPath() {
	const char* home = std::getenv("HOME");
	if(!home) {
		throw std::runtime_error{"HOME не задан"};
	}

	return fs::path{home} / ".config" / "oytrix";
}
