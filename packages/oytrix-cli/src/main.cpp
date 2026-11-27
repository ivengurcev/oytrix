#include <iostream>
#include <oytrix/version.hpp>
#include <oytrix/http.hpp>

int main() {
    std::cout << "Oytrix: " << version() << '\n';
	oytrix::httpGet("https://matrix.rodopis.online/_matrix/client/versions");
	return 0;
}


