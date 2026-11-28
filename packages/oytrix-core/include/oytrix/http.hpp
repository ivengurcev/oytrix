#include <string>

namespace oytrix {

	struct HttpResponse {
		long status;
		std::string body;
	};
	
	HttpResponse httpGet(const std::string& url);
	HttpResponse httpPost(
		const std::string& url,
		const std::string& body
	);
}
