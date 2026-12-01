#ifndef DCCSENDER_HPP
#define DCCSENDER_HPP

#include <string>
#include <fstream>
#include <stdexcept>
#include <vector>

#include <cerrno>
#include <cstring>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/*
 *
 */
class DccSender {
	
	public:
	
		enum			Limits {
		
			CHUNK_SIZE			= 8192,
			CLOSE_TIMEOUT_SEC 	= 10
		};

	explicit			DccSender(const std::string& filePath);

						~DccSender();

	unsigned long		size() const;
	unsigned short		listenOnFreePort();
	bool				waitForPeer(int timeoutSeconds);
	bool				sendFile();

	private:

		std::string 	_filePath;
		unsigned long 	_size;
		int 			_listenFd;
		int 			_peerFd;

						DccSender(const DccSender& other);
	DccSender&			operator=(const DccSender& other);

	bool				sendAll(const std::string& data);
	void				waitForPeerToClose(int timeoutSeconds);
};

#endif
