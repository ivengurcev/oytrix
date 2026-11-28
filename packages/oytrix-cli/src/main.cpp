#include <exception>
#include <iostream>
#include <oytrix/version.hpp>
#include <oytrix/matrix.hpp>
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

	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}
	return 0;
}


