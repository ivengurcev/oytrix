#include <cstddef>
#include <memory>
#include <oytrix/http.hpp>
#include <curl/curl.h>
#include <stdexcept>
#include <string>
#include <utility>
namespace {
	std::size_t writeCallback(
		char* data, 
		std::size_t size,
		std::size_t nmemb,
		void* userdata
	) {
		auto* body = static_cast<std::string*>(userdata);
		std::size_t bytes = size * nmemb;

		try {
			body->append(data, bytes);
			return bytes;
		} catch (...) {
			return 0;
		}
	}

	void checkCurl(CURLcode result) {
		if(result != CURLE_OK) {
			throw std::runtime_error(curl_easy_strerror(result));
		}
	}

	class CurlRuntime {
	public:
		CurlRuntime() {
			checkCurl(curl_global_init(CURL_GLOBAL_DEFAULT));
		}
		~CurlRuntime() {
			curl_global_cleanup();
		}
		CurlRuntime(const CurlRuntime&) = delete;
		CurlRuntime& operator=(const CurlRuntime&) = delete;

	};

	void ensureCurlInitialized() {
		static CurlRuntime runtime;
	}

	oytrix::HttpResponse httpRequest(const std::string &url, const std::string* postBody) {
		ensureCurlInitialized();

		std::string body;
		std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
			curl_slist_append(nullptr, "Content-Type: application/json"),
			curl_slist_free_all
		);

		if(!headers) {
			throw std::runtime_error{"Failed to create HTTP headers"};
		}

		std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), curl_easy_cleanup);

		if(!curl) {
			throw std::runtime_error{"не могу создать curl"};
		}

		if(postBody != nullptr) {
			checkCurl(curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, postBody->c_str()));
			checkCurl(curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get()));
		}
		checkCurl(curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str()));
		checkCurl(curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT, 10L));
		checkCurl(curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT, 30L));
		checkCurl(curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, writeCallback));
		checkCurl(curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &body));
		checkCurl(curl_easy_perform(curl.get()));
		
		long status = 0;
		checkCurl(curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &status));

		return oytrix::HttpResponse {
			.status = status,
			.body = std::move(body)
		};
	}
}

oytrix::HttpResponse oytrix::httpGet(const std::string &url) {
	return httpRequest(url, nullptr);
}
oytrix::HttpResponse oytrix::httpPost(const std::string &url, const std::string &body) {
	return httpRequest(url, &body);
}
