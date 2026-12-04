#pragma once

#include <string>
#include <vector>

namespace oytrix {

	using HttpHeaders = std::vector<std::string>;
	struct HttpResponse {
		long status;
		std::string body;
	};
	
	HttpResponse httpGet(
		const std::string& url,
		const HttpHeaders& headers = {}
	);

	HttpResponse httpPost(
		const std::string& url,
		const std::string& body,
		const HttpHeaders& headers = {}
	);
	HttpResponse httpPut(
		const std::string& url,
		const std::string& body,
		const HttpHeaders& headers = {}
	);
}
