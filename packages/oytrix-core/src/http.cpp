#include <cstddef>
#include <memory>
#include <oytrix/http.hpp>
#include <curl/curl.h>
#include <stdexcept>
#include <string>
#include <utility>
namespace {
	enum class HttpMethod {
		Get,
		Post,
		Put
	};
	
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

	oytrix::HttpResponse httpRequest(
		HttpMethod method,
		const std::string &url, 
		const std::string* requestBody, 
		const oytrix::HttpHeaders &userHeaders
	) {
		ensureCurlInitialized();
		if((method == HttpMethod::Post or method == HttpMethod::Put) and requestBody == nullptr) {
			throw std::runtime_error{"body required"};
		}
		std::string body;
		std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers(
			nullptr,
			curl_slist_free_all
		);
		auto appendHeader = [&headers](const char* value) {
			auto* updated = curl_slist_append(headers.get(), value);
			if(!updated) {
				throw std::runtime_error{"Failed to append HTTP header"};
			}
			if(!headers) {
				headers.reset(updated);
			}
		};

		std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl(curl_easy_init(), curl_easy_cleanup);

		if(!curl) {
			throw std::runtime_error{"не могу создать curl"};
		}

		if(method == HttpMethod::Post or method == HttpMethod::Put) {
			if(method == HttpMethod::Put) {
				checkCurl(curl_easy_setopt(curl.get(), CURLOPT_CUSTOMREQUEST, "PUT"));
			}
			checkCurl(curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, requestBody->c_str()));
			appendHeader("Content-Type: application/json");			
		}
        for(const auto& uHeader: userHeaders) {
			appendHeader(uHeader.c_str());
		}
		if(headers){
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

oytrix::HttpResponse oytrix::httpGet(const std::string &url, const HttpHeaders& headers) {
	return httpRequest(HttpMethod::Get, url, nullptr, headers);
}
oytrix::HttpResponse oytrix::httpPost(const std::string &url, const std::string &body, const HttpHeaders& headers) {
	return httpRequest(HttpMethod::Post, url, &body, headers);
}
oytrix::HttpResponse oytrix::httpPut(const std::string &url, const std::string &body, const HttpHeaders& headers) {
	return httpRequest(HttpMethod::Put, url, &body, headers);
}
