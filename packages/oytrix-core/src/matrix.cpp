#include <oytrix/matrix.hpp>
#include <oytrix/http.hpp>
#include <stdexcept>
#include <string>
#include <vector>
#include <boost/json.hpp>

namespace {
	oytrix::HttpResponse okEnsure(const oytrix::HttpResponse response) {
		if(response.status != 200) {
			throw std::runtime_error{"HTTP error: " + std::to_string(response.status)};
		}
		return response;
	}
}

std::vector<std::string> oytrix::getServerVersions(const std::string &homeserver) {
	auto answer = okEnsure(oytrix::httpGet(homeserver + "/_matrix/client/versions")); 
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
	auto answer = okEnsure(httpPost(homeserver + "/_matrix/client/v3/login", queryBody));
	auto jsonAnswer = boost::json::parse(answer.body);
	const auto& jsonAnswerObject = jsonAnswer.as_object();
	
	return Session{
		.homeserver = homeserver,
		.userId = boost::json::value_to<std::string>(jsonAnswerObject.at("user_id")),
		.deviceId = boost::json::value_to<std::string>(jsonAnswerObject.at("device_id")),
		.accessToken = boost::json::value_to<std::string>(jsonAnswerObject.at("access_token"))
	};
}
