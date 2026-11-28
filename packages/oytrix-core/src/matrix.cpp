#include <oytrix/matrix.hpp>
#include <oytrix/http.hpp>
#include <stdexcept>
#include <string>
#include <vector>
#include <boost/json.hpp>

namespace {
	constexpr char MATRIX_API_PREFIX[] = "/_matrix/client/v3";
	oytrix::HttpResponse ensureOk(const oytrix::HttpResponse response) {
		if(response.status != 200) {
			throw std::runtime_error{"HTTP error: " + std::to_string(response.status)};
		}
		return response;
	}
	std::vector<std::string> authHeaders(const oytrix::Session& session) {
		return {"Authorization: Bearer " + session.accessToken};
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
std::string oytrix::createRoom(const Session &session, const std::string &name) {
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
std::string oytrix::getRoomName(const Session &session, const std::string &roomId) {
	auto answer = ensureOk(oytrix::httpGet(
		session.homeserver + MATRIX_API_PREFIX + "/rooms/" + roomId + "/state/m.room.name",
		authHeaders(session)
	));
	auto json = boost::json::parse(answer.body);
	return boost::json::value_to<std::string>(json.as_object().at("name"));
}
