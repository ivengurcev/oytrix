#pragma once

#include <functional>
#include <mutex>
#include <oytrix/matrix.hpp>
#include <stop_token>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
namespace oytrix {
	using MessageCallback = std::function<void(
		const std::string& roomId,
		const Message& message
	)>;

	class OytrixClient {
	public:
		explicit OytrixClient(Session session);
		const Session& getSession() const;
		void startSync();
		void stopSync();
		std::vector<Message> getMessages(
			const std::string& roomId
		) const;
		std::vector<Room> getRooms() const;
		std::string sendMessage(
			const std::string& roomId,
			const std::string& message
		) const;
		void setMessageCallback(MessageCallback callback);

	private:
		Session session_;
		mutable std::mutex stateMutex_;
		std::unordered_map<std::string, std::vector<Message>> messages_;
		std::string nextBatch_;
		std::unordered_map<std::string, Room> rooms_;
		MessageCallback messageCallback_;
		std::jthread syncWorker_; //must be last

		void syncLoop(std::stop_token stop);
	};
}
