#include "oytrix/matrix.hpp"
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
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
			{
				std::lock_guard lock{stateMutex_};
				for (const auto& room : syncResult.rooms) {
					// messages_[room.roomId] = room.messages; 
					auto& messages = messages_[room.roomId];
					messages.insert(
						messages.end(),
						room.messages.begin(),
						room.messages.end()
					);
					auto& curRoom = rooms_[room.roomId];
					curRoom.roomId = room.roomId;
					if(room.name) {
						curRoom.name = *room.name;
					}
				}
			}
			const bool isInitialSync = nextBatch_.empty();
			nextBatch_ = syncResult.nextBatch;
			if(!isInitialSync and messageCallback_) {//
				for(const auto& room: syncResult.rooms) {
					for(const auto& message: room.messages) {
						messageCallback_(room.roomId, message);
					}
				}	
			}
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

std::vector<oytrix::Message> oytrix::OytrixClient::getMessages(
	const std::string& roomId
) const {
	std::lock_guard lock(stateMutex_);
	
	auto it = messages_.find(roomId);

	if(it != messages_.end()) {
		return it->second;	
	}
	return {};
}

std::vector<oytrix::Room> oytrix::OytrixClient::getRooms() const {
	std::lock_guard lock(stateMutex_);

	std::vector<oytrix::Room> result;
	result.reserve(rooms_.size());
	for(const auto& [roomId, room]: rooms_) {
		result.push_back(room);	
	}
	return result;
}
std::string oytrix::OytrixClient::sendMessage(
	const std::string& roomId, 
	const std::string &message
) const {
	auto timestamp = std::chrono::system_clock::now()
			.time_since_epoch()
			.count();

	return oytrix::sendMessage(
			session_, 
			roomId, 
			std::to_string(timestamp), 
			message
	);
}
void oytrix::OytrixClient::setMessageCallback(MessageCallback callback) {
	messageCallback_ = std::move(callback);
}
