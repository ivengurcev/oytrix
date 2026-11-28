#include <exception>
#include <iostream>
#include <oytrix/version.hpp>
#include <oytrix/matrix.hpp>
#include <oytrix/http.hpp>
#include <string>



int main() {
    std::cout << "Oytrix: " << version() << '\n';
	try {
		auto session = oytrix::login(
			"https://matrix.rodopis.online",
			"@oytrix:rodopis.online",
			"oytrixtest"
		);

		std::cout << "Login: " << session.userId << " Device: " << session.deviceId << '\n';
		
		//auto roomId = oytrix::createRoom(session, "Oytrix Test");
		//std::cout << "Created room: " << roomId << '\n';

		auto rooms = oytrix::getJoinedRooms(session);
		for (const auto& room : rooms) {
			std::cout << oytrix::getRoomName(session, room) << '\n';
		}


	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}

	return 0;
}


