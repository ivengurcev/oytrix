#include "oytrix/client.hpp"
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
		
		oytrix::OytrixClient client{session};
		client.startSync();

		std::string command;

		while (std::getline(std::cin, command)) {
			if (command == "/quit") {
				break;
			}

			if (command == "/history") {
				// for (const auto& message : client.getMessages()) {
				// 	std::cout << message.sender << ": "
				// 			  << message.body << '\n';
				// }
			}
		}

		client.stopSync();


	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}

	return 0;
}


