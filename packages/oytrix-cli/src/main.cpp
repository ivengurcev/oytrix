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

		if (!rooms.empty()) {
			auto roomId = rooms.front();
			auto eventId = oytrix::sendMessage(
				session,
				roomId,
				"test-001",
				"Hello from Oytrix!"
			);

			std::cout << "Sent: " << eventId << '\n';
			for (const auto& message : oytrix::getMessages(session, roomId)) {
				std::cout << message.sender << ": "
						  << message.body << '\n';
			}
		}


	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}

	return 0;
}


