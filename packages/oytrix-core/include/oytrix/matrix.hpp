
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
	std::vector<std::string> getJoinedRooms(const Session& session);
	std::string createRoom(const Session& session, const std::string& name);
	std::string getRoomName(const Session& session, const std::string& roomId);
}
