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
        auto initial = oytrix::sync(session);

		std::cout << "Initial sync: " << initial.nextBatch << '\n';

		for (const auto& room : initial.rooms) {
			std::cout << "Room: " << room.roomId << '\n';

			for (const auto& message : room.messages) {
				std::cout << message.sender << ": "
						  << message.body << '\n';
			}
		}
		oytrix::sendMessage(
			session,
			initial.rooms.front().roomId,
			"sync-test-001",
			"Incremental sync test"
		);
		auto update = oytrix::sync(session, initial.nextBatch);

		std::cout << "Incremental sync: " << update.nextBatch << '\n';

		for (const auto& room : update.rooms) {
			std::cout << "Room: " << room.roomId << '\n';

			for (const auto& message : room.messages) {
				std::cout << message.sender << ": "
						  << message.body << '\n';
			}
		}
		// if (!rooms.empty()) {
		// 	auto roomId = rooms.front();
		// 	auto eventId = oytrix::sendMessage(
		// 		session,
		// 		roomId,
		// 		"test-001",
		// 		"Hello from Oytrix!"
		// 	);
		//
		// 	std::cout << "Sent: " << eventId << '\n';
		// 	for (const auto& message : oytrix::getMessages(session, roomId)) {
		// 		std::cout << message.sender << ": "
		// 				  << message.body << '\n';
		// 	}
		// }


	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}

	return 0;
}


