#include "DccSender.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------             OCF            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
				DccSender::DccSender(const std::string& filePath)
					:	_filePath(filePath),
						_size(0),
						_listenFd(-1),
						_peerFd(-1) {
	std::ifstream file(_filePath.c_str(), std::ios::binary);

	if (!file)
		throw std::runtime_error("cannot open " + _filePath);

	file.seekg(0, std::ios::end);
	std::streamoff end = file.tellg();
	_size = static_cast<unsigned long>(end);
}

/**
 * 
 */
				DccSender::~DccSender() {
	if (_peerFd != -1)
		::close(_peerFd);
	if (_listenFd != -1)
		::close(_listenFd);
}

/* ------------------------------------------------------------------------ */

/* ----------------------    CONECTION MANAGMENT     ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *	Could be improved:
 *		- let the OS pick any port; bind to a fixed range (e.g. 50000 - 50100)
 */
unsigned short	DccSender::listenOnFreePort() {

	_listenFd = ::socket(AF_INET, SOCK_STREAM, 0);

	if (_listenFd == -1)
		throw std::runtime_error("socket() failed");

	struct sockaddr_in address;

	std::memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_ANY);
	address.sin_port = htons(0);

	socklen_t length = sizeof(address);

	if (::bind(_listenFd, reinterpret_cast<struct sockaddr*>(&address), sizeof(address)) == -1
		|| ::listen(_listenFd, 1) == -1
		|| ::getsockname(_listenFd, reinterpret_cast<struct sockaddr*>(&address), &length) == -1)
		throw std::runtime_error("cannot open a DCC port");
	return ntohs(address.sin_port);
}

/**
 * 
 */
bool 			DccSender::waitForPeer(int timeoutSeconds) {
	struct pollfd entry;

	entry.fd = _listenFd;
	entry.events = POLLIN;
	entry.revents = 0;

	if (::poll(&entry, 1, timeoutSeconds * 1000) <= 0)
		return false;

	_peerFd = ::accept(_listenFd, NULL, NULL);
	return _peerFd != -1;
}

/**
 * 
 */
void 			DccSender::waitForPeerToClose(int timeoutSeconds) {
	::shutdown(_peerFd, SHUT_WR);

	std::vector<char> scratch(256);
	while (true) {
		struct pollfd entry;

		entry.fd = _peerFd;
		entry.events = POLLIN;
		entry.revents = 0;

		if (::poll(&entry, 1, timeoutSeconds * 1000) <= 0)
			return;

		if (::recv(_peerFd, &scratch[0], scratch.size(), 0) <= 0)
			return;
	}
}

/* ------------------------------------------------------------------------ */

/* ----------------------       FILE MANAGMENT       ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
unsigned long 	DccSender::size() const {
	return (_size);
}

/**
 * 
 */
bool 			DccSender::sendAll(const std::string& data) {
	std::size_t total = 0;

	while (total < data.size()) {
		ssize_t count = ::send(_peerFd, data.data() + total, data.size() - total, 0);

		if (count < 0 && errno == EINTR)
			continue;

		if (count <= 0)
			return (false);
		total += static_cast<std::size_t>(count);
	}
	return (true);
}

/**
 * 
 */
bool 			DccSender::sendFile() {
	std::ifstream		file(_filePath.c_str(), std::ios::binary);
	unsigned long		sent = 0;

	std::vector<char>	buffer(static_cast<std::size_t>(CHUNK_SIZE));

	if (!file)
		return (false);

	while (sent < _size) {

		std::size_t		wanted	= buffer.size();

		if (_size - sent < wanted)
			wanted = static_cast<std::size_t>(_size - sent);

		file.read(&buffer[0], static_cast<std::streamsize>(wanted));

		std::streamsize	got		= file.gcount();

		if (got <= 0)
			return (false);

		if (!sendAll(std::string(&buffer[0], static_cast<std::size_t>(got))))
			return (false);

		sent += static_cast<unsigned long>(got);
	}

	waitForPeerToClose(CLOSE_TIMEOUT_SEC);
	return (true);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            END             ---------------------- */

/* ------------------------------------------------------------------------ */