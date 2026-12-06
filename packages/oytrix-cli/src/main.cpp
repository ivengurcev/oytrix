#include "oytrix/client.hpp"
#include "oytrix/session.hpp"
#include "settings.hpp"
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <oytrix/version.hpp>
#include <oytrix/matrix.hpp>
#include <oytrix/http.hpp>
#include <stdexcept>
#include <string>
#include <syncstream>
#include <vector>

namespace {
	void printHistory(const oytrix::OytrixClient& client, const std::string& roomId) {
		for(const auto& message: client.getMessages(roomId)) {
			std::osyncstream(std::cout) << message.sender << ": "
					  << message.body << '\n';
		}
	}
	void printRooms(const oytrix::OytrixClient& client, std::vector<oytrix::Room>& rooms) {
		rooms = client.getRooms();
		for(std::size_t i=0; i < rooms.size(); i++) {
			const auto& room = rooms[i];

			std::osyncstream(std::cout) << i+1 << ". " << (room.name.empty() ? room.roomId : room.name) << '\n'; 
		}
	}
}

int main() {
    std::cout << "Oytrix: " << version() << '\n';
	try {
		auto session = oytrix::login(
			"https://matrix.rodopis.online",
			"@oytrix:rodopis.online",
			"oytrixtest"
		);

		auto settingsPath = getSettingsPath();

		const std::filesystem::path lastUserSessionPath = settingsPath / "last_user.json";
		oytrix::saveSession(lastUserSessionPath, session);
		
		auto lastUserSession = oytrix::loadSession(lastUserSessionPath);

		std::cout << "LastLogin: " << lastUserSession.userId << " Device: " << lastUserSession.deviceId << '\n';
		std::cout << "Login: " << session.userId << " Device: " << session.deviceId << '\n';
		std::mutex currentRoomMutex;
		std::string currentRoom;


		oytrix::OytrixClient client{session};
		client.setMessageCallback([&currentRoom, &currentRoomMutex](
			const std::string& roomId,
			const oytrix::Message& message
		) {
			bool isCurrentRoom;
			{	
				std::lock_guard lock{currentRoomMutex};
				isCurrentRoom = currentRoom == roomId;
			}
			if(isCurrentRoom) {
				std::osyncstream(std::cout)
					<< "room:" << roomId
					<< "\t|" << message.body << '\n';
			}
		});


		client.startSync();

		std::string input;
		std::vector<oytrix::Room> rooms;
		
		while (std::getline(std::cin, input)) {
			if (input.empty()) {
				continue;
			}
			if (input == "/quit") {
				break;
			} else if (input == "/history") {
				if(currentRoom.empty()) {
					std::osyncstream(std::cerr) << "Сначала выберите чат\n";
					printRooms(client, rooms);
					continue;
				}
				printHistory(client, currentRoom);
			} else if (input == "/rooms") {
				printRooms(client, rooms);
			} else if (input.starts_with("/open ")) {
				auto strId = input.substr(6);
				try {
					std::size_t pos;
					auto roomNumber = std::stoi(strId, &pos);
					if(
						pos != strId.size()
						or roomNumber <= 0 
						or static_cast<std::size_t>(roomNumber) > rooms.size()
					) {
						throw std::invalid_argument(
							"Номер комнаты от 1 до " 
								+ std::to_string(rooms.size())
						);
					}
					{
						std::lock_guard lock{currentRoomMutex};
						currentRoom = rooms[roomNumber - 1].roomId;
					}
					printHistory(client, currentRoom);	
				} catch (const std::exception& e) {
					std::osyncstream(std::cerr) << "symbol: "<< strId << ", Error: "  << e.what() << '\n';
				}

			} else if(input.starts_with('/')) {
				std::osyncstream(std::cerr) << "Неизвестная комманда" << '\n';				
 			} else if(currentRoom.empty()) {
				std::osyncstream(std::cerr) << "Выберите чат" << '\n';
				printRooms(client, rooms);
			} else {// message
				try {
					auto gessageId = client.sendMessage(currentRoom, input);
				} catch (const std::exception& e) {
					std::osyncstream(std::cerr) << "Ошибка при отправке\n" << e.what() << '\n'; 
				}
			}
		}

		client.stopSync();


	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}

	return 0;
}


