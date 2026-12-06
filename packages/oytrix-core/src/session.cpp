#include "oytrix/session.hpp"
#include "oytrix/matrix.hpp"
#include <boost/describe.hpp>
#include <boost/json.hpp>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

namespace fs = std::filesystem;

namespace oytrix {
    BOOST_DESCRIBE_STRUCT(
        Session,
        (),
        (homeserver, userId, deviceId, accessToken)
    )
}

void oytrix::saveSession(const fs::path &path, const Session &session) {
	if (const auto parent = path.parent_path(); !parent.empty()) {
		fs::create_directories(parent);
	}

	auto json = boost::json::value_from(session);

	// std::ofstream file{path};
	// if(!file) {
	// 	throw std::runtime_error{"Не могу открыть файл"};
	// }
	//
	// file << boost::json::serialize(json);
	// file.close();
	//
	// if(!file) {
	// 	throw std::runtime_error{"Не могу записать в файл"};
	// }
	//
	auto dataToSave = boost::json::serialize(json);

	int fd = ::open(
		path.c_str(),
		O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC,
		0600
	);

	if (fd == -1) {
		throw std::runtime_error{"Не получилось открыть файл"};
	}
	if (::fchmod(fd, 0600) == -1) {
		::close(fd);
		throw std::runtime_error{"Не получилось изменить права файла"};
	}

	auto writedBytesCount = ::write(fd, dataToSave.data(), dataToSave.size());
	::close(fd);

	if(
		writedBytesCount < 0 
		or static_cast<std::size_t>(writedBytesCount) != dataToSave.size()
	) {
		throw std::runtime_error{"Не получилось записать"};
	}
}

oytrix::Session oytrix::loadSession(const fs::path &path) {
	std::ifstream file{path};
	if(!file) {
		throw std::runtime_error{"Не могу открыть файл настроек"};
	}

	std::string line;
	std::string buffer;
	while (std::getline(file, line)) {
		buffer += line;
		buffer += '\n';
	}

	if (file.bad() or !file.eof()) {
		throw std::runtime_error{"Не могу прочитать файл"};
	}

	auto json = boost::json::parse(buffer);
	return boost::json::value_to<oytrix::Session>(json);
	

	
}
