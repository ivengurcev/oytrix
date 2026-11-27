#include <curl/curl.h>
#include <curl/easy.h>
#include <iostream>
#include <oytrix/http.hpp>
#include <curl/curl.h>
void oytrix::httpGet(const std::string &url) {
	CURL* curl = curl_easy_init();
	
	if(!curl) {
		return;
	}

	curl_easy_setopt(curl, CURLOPT_URL, &url);
	CURLcode result = curl_easy_perform(curl);
	curl_easy_cleanup(curl);
	if(result != CURLE_OK) {
		std::cerr << curl_easy_strerror(result) << '\n';
	}

}
