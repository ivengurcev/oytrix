#include <optional>
#include <oytrix/matrix.hpp>
#include <oytrix/http.hpp>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
#include <boost/json.hpp>

namespace {
	constexpr char MATRIX_API_PREFIX[] = "/_matrix/client/v3";

	struct SyncEvents {
		std::vector<oytrix::Message> messages;
		std::optional<std::string> roomName;
	};

	oytrix::HttpResponse ensureOk(oytrix::HttpResponse response) {
		if(response.status != 200) {
			throw std::runtime_error{"HTTP error: " + std::to_string(response.status)};
		}
		return response;
	}
	std::vector<std::string> authHeaders(const oytrix::Session& session) {
		return {"Authorization: Bearer " + session.accessToken};
	}

	SyncEvents extractEvents(const boost::json::array& events) {
		// std::vector<oytrix::Message> result;
		SyncEvents result;
		for(const auto& event: events) {
			const auto& eventData = event.as_object();
			const auto& eventType = eventData.at("type").as_string();
			if(eventType == "m.room.message") {
				const auto& content = eventData.at("content").as_object();
				if (!content.contains("msgtype")
					or content.at("msgtype").as_string() != "m.text" 
					or !content.contains("body")
				) {
					continue;
				}
				result.messages.push_back({
					.eventId = boost::json::value_to<std::string>(eventData.at("event_id")),
					.sender = boost::json::value_to<std::string>(eventData.at("sender")),
					.body = boost::json::value_to<std::string>(content.at("body")),
					.timestamp = eventData.at("origin_server_ts").as_int64()
				});
			} else if (eventType == "m.room.name") {
				const auto& content = eventData.at("content").as_object();
				if (!content.contains("name")) {
					continue;
				}
				result.roomName = boost::json::value_to<std::string>(content.at("name"));
			}
		}
		return result;
	}
	
	void extractMessages(
		std::vector<oytrix::RoomUpdate>& messages,  
		const boost::json::object& roomTypeNode
	) {

		for(const auto& roomEntry: roomTypeNode) {
			auto roomId = roomEntry.key();
			const auto& roomData = roomEntry.value();
			const auto& roomDataObject = roomData.as_object();			
			oytrix::RoomUpdate roomUpdate{
				.roomId = roomId,
			};
			if(roomDataObject.contains("state")) {
				const auto& stateNode = roomDataObject.at("state").as_object();
				if(stateNode.contains("events")) {
					const auto& stateEventNode = stateNode.at("events").as_array();
					auto stateEvents = extractEvents(stateEventNode);
					roomUpdate.name = std::move(stateEvents.roomName);
				}
			}
			if(roomDataObject.contains("timeline")) {
				const auto& events = roomDataObject.at("timeline")
					.as_object().at("events").as_array();
				auto syncEvents = extractEvents(events);
				if(syncEvents.roomName) {
					roomUpdate.name = std::move(syncEvents.roomName);
				}
				roomUpdate.messages = std::move(syncEvents.messages);
			}
			messages.push_back(std::move(roomUpdate));
		}
	}
}

std::vector<std::string> oytrix::getServerVersions(const std::string &homeserver) {
	auto answer = ensureOk(oytrix::httpGet(homeserver + "/_matrix/client/versions")); 
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::vector<std::string>>(json.as_object().at("versions"));
}

oytrix::Session oytrix::login(const std::string &homeserver, const std::string &username, const std::string &password) {
	boost::json::object queryData{
		{"type", "m.login.password"},
		{"identifier", boost::json::object{
			{"type", "m.id.user"},
			{"user", username}
		}},
		{"password", password},
		{"initial_device_display_name", "Oytrix"}
	};
	auto queryBody = boost::json::serialize(queryData);
	auto answer = ensureOk(httpPost(homeserver + MATRIX_API_PREFIX + "/login", queryBody));
	auto jsonAnswer = boost::json::parse(answer.body);
	const auto& jsonAnswerObject = jsonAnswer.as_object();
	
	return Session{
		.homeserver = homeserver,
		.userId = boost::json::value_to<std::string>(jsonAnswerObject.at("user_id")),
		.deviceId = boost::json::value_to<std::string>(jsonAnswerObject.at("device_id")),
		.accessToken = boost::json::value_to<std::string>(jsonAnswerObject.at("access_token"))
	};
}
std::vector<std::string> oytrix::getJoinedRooms(const Session &session){
	auto answer = ensureOk(oytrix::httpGet(
		session.homeserver + MATRIX_API_PREFIX + "/joined_rooms",
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::vector<std::string>>(json.as_object().at("joined_rooms"));
}
std::string oytrix::createRoom(
	const Session &session, 
	const std::string &name
) {
	boost::json::object queryData{
		{"name", name},
		{"visibility", "private"},
		{"preset", "private_chat"}
	};
	auto queryBody = boost::json::serialize(queryData);
	auto answer = ensureOk(oytrix::httpPost(
		session.homeserver + MATRIX_API_PREFIX + "/createRoom",
		queryBody,
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::string>(json.as_object().at("room_id"));
}
std::string oytrix::getRoomName(
	const Session &session, 
	const std::string &roomId
) {
	auto answer = ensureOk(oytrix::httpGet(
		session.homeserver + MATRIX_API_PREFIX + "/rooms/" + roomId 
		+ "/state/m.room.name",
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::string>(json.as_object().at("name"));
}
std::string oytrix::sendMessage(
	const Session &session, 
	const std::string &roomId, 
	const std::string &transactionId, 
	const std::string &message
) {
	boost::json::object queryData{
		{"msgtype", "m.text"},
		{"body", message},
	};
	auto queryBody = boost::json::serialize(queryData);
	auto answer = ensureOk(oytrix::httpPut(
		session.homeserver + MATRIX_API_PREFIX + "/rooms/" + roomId 
			+ "/send/m.room.message/" + transactionId,
		queryBody,
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::string>(json.as_object().at("event_id"));
}

std::vector<oytrix::Message> oytrix::getMessages(
	const Session &session, 
	const std::string &roomId,
	int limit
) {
	auto answer = ensureOk(oytrix::httpGet(
		session.homeserver + MATRIX_API_PREFIX + "/rooms/" + roomId 
		+ "/messages?dir=b&limit=" + std::to_string(limit),
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	const auto& events = json.as_object().at("chunk").as_array();
	auto syncEvents = extractEvents(events);
	return syncEvents.messages;
}

oytrix::SyncResult oytrix::sync(const Session &session, const std::string& since) {

	auto answer = ensureOk(oytrix::httpGet(
		session.homeserver + MATRIX_API_PREFIX + "/sync" 
			+ (since != "" ? ("?since=" + since + "&timeout=5000") : "") ,
		authHeaders(session)
	));
	std::vector<oytrix::RoomUpdate> rooms;
	auto json = boost::json::parse(answer.body);
    const auto& jsonData = json.as_object();	
	if(jsonData.contains("rooms")) {
		const auto& roomsObject = jsonData.at("rooms").as_object();

		if(roomsObject.contains("join")) {
			const auto& joinObject = roomsObject.at("join").as_object();
			extractMessages(rooms, joinObject);
		}
	}
	
	return {
		.nextBatch = boost::json::value_to<std::string>(jsonData.at("next_batch")),
		.rooms = std::move(rooms)
	};
}

void oytrix::inviteUser(
		const Session &session, 
		const std::string &roomId, 
		const std::string &userId
) {
	boost::json::object queryData{{"user_id", userId}};
	auto queryBody = boost::json::serialize(queryData);
	auto answer = ensureOk(oytrix::httpPost(
		session.homeserver + MATRIX_API_PREFIX + "/rooms/" + roomId 
			+ "/invite",
		queryBody,
		authHeaders(session)
	));
}
