
#include <string>
#include <vector>
namespace oytrix {
	struct Session {
		std::string homeserver;
		std::string userId;
		std::string deviceId;
		std::string accessToken;
	};
	std::vector<std::string> getServerVersions(
		const std::string& homeserver
	);
	Session login(
		const std::string& homeserver,
		const std::string& username,
		const std::string& password
	);
}
