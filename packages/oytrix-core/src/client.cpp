#include "oytrix/matrix.hpp"
#include <iostream>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <oytrix/client.hpp>
#include <vector>

oytrix::OytrixClient::OytrixClient(oytrix::Session session)
	: session_(std::move(session)) {}

		

const oytrix::Session& oytrix::OytrixClient::getSession() const {
	return session_;
}

void oytrix::OytrixClient::syncLoop(std::stop_token stop) {
	oytrix::SyncResult syncResult;
	try {
		while (!stop.stop_requested()) {
			syncResult = oytrix::sync(session_, nextBatch_);
			std::lock_guard lock{messagesMutex_};
			for (const auto& room : syncResult.rooms) {
				messages_[room.roomId] = room.messages; 
			}
			nextBatch_ = syncResult.nextBatch;
		}
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << '\n';
		return;
	}
}

void oytrix::OytrixClient::startSync() {
	if(syncWorker_.joinable()) {
		return;
	}
	syncWorker_ = std::jthread{[this](std::stop_token stop) {
		syncLoop(stop);	
	}};
}

void oytrix::OytrixClient::stopSync() {
	if(syncWorker_.joinable()) {
		syncWorker_.request_stop();
		syncWorker_.join();
	}
}

// std::unordered_map<std::string, std::vector<oytrix::Message>> oytrix::OytrixClient::getMessages() const {
// 	std::lock_guard lock(messagesMutex_);
// 	return messages_;
// }
std::vector<oytrix::Message> oytrix::OytrixClient::getMessages(
	const std::string& roomId
) const {
	std::lock_guard lock(messagesMutex_);

	auto it = messages_.find(roomId);
	if(it != messages_.end()) {
		return it->second;
	}
	return {};
}
