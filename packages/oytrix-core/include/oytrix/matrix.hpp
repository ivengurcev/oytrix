
#include <cstdint>
#include <string>
#include <vector>
namespace oytrix {
	struct Session {
		std::string homeserver;
		std::string userId;
		std::string deviceId;
		std::string accessToken;
	};
	struct Message {
		std::string eventId;
		std::string sender;
		std::string body;
		std::int64_t timestamp;
	};
	struct RoomUpdate {
		std::string roomId;
		std::vector<Message> messages;
	};
	struct SyncResult {
		std::string nextBatch;
		std::vector<RoomUpdate> rooms;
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
	std::string sendMessage(
		const Session& session,
		const std::string& roomId,
		const std::string& transactionId,
		const std::string& message
	);
	std::vector<Message> getMessages(
		const Session& session,
		const std::string& roomId,
		int limit = 20
	);
	SyncResult sync(const Session& session, const std::string& since = {});
}
