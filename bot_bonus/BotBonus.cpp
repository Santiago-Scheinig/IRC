#include "BotBonus.hpp"
#include "DccSender.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------             OCF            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
				BotBonus::BotBonus(const std::string& host, const std::string& port, const std::string& password, const std::string& nick, const std::string& directory)
					:	_host(host),
						_port(port),
						_password(password),
						_nick(nick),
						_directory(directory),
						_inputBuffer(),
						_serverFd(-1) {}

/**
 * 
 */
				BotBonus::~BotBonus() {
	if (_serverFd != -1)
		::close(_serverFd);
}

/* ------------------------------------------------------------------------ */

/* ----------------------    CONECTION MANAGMENT     ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
void			 BotBonus::connectToServer() {
	struct addrinfo	hints;

	std::memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	struct addrinfo*	results = NULL;
	if (::getaddrinfo(_host.c_str(), _port.c_str(), &hints, &results) != 0)
		throw std::runtime_error("cannot resolve " + _host);

	for (struct addrinfo* candidate = results; candidate != NULL; candidate = candidate->ai_next) {
		_serverFd = ::socket(AF_INET, SOCK_STREAM, 0);
		if (_serverFd == -1)
			continue;
		if (::connect(_serverFd, candidate->ai_addr, candidate->ai_addrlen) == 0)
			break;
		::close(_serverFd);
		_serverFd = -1;
	}
	::freeaddrinfo(results);

	if (_serverFd == -1)
		throw std::runtime_error("cannot connect to " + _host + ":" + _port);
}

/**
 * 
 */
void 			BotBonus::registerOnServer() {

	if (!_password.empty())
		sendLine("PASS " + _password);
	sendLine("NICK " + _nick);
	sendLine("USER " + _nick + " 0 * :BotBonus file bot");
	sendLine("CAP END");
}

/* ------------------------------------------------------------------------ */

/* ----------------------   INPUT/OUTPUT MANAGMENT   ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *	Could be improved:
 *		- A server that never sends '\n' makes the buffer grow forever; cap its size.
 */
bool			BotBonus::readLine(std::string& line) {
	while (true) {

		std::string::size_type	end = _inputBuffer.find('\n');

		if (end != std::string::npos) {
			line = _inputBuffer.substr(0, end);
			_inputBuffer.erase(0, end + 1);
			if (!line.empty() && line[line.size() - 1] == '\r')
				line.erase(line.size() - 1);
			return (true);
		}

		std::vector<char>	chunk(1024);
		ssize_t				count = ::recv(_serverFd, &chunk[0], chunk.size(), 0);

		if (count <= 0)
			return false;
		_inputBuffer.append(&chunk[0], static_cast<std::size_t>(count));
	}
}

/**
 * 
 */
void 			BotBonus::sendLine(const std::string& line) {
	std::string	clean 	= line;
	std::size_t total 	= 0;

	std::replace(clean.begin(), clean.end(), '\r', ' ');
	std::replace(clean.begin(), clean.end(), '\n', ' ');

	clean += "\r\n";

	while (total < clean.size()) {
		ssize_t count = ::send(_serverFd, clean.data() + total, clean.size() - total, 0);

		if (count <= 0)
			throw std::runtime_error("lost the connection to the server");

		total += static_cast<std::size_t>(count);
	}
}

/**
 * 
 */
void 			BotBonus::sendMessage(const std::string& target, const std::string& text) {
	sendLine("PRIVMSG " + target + " :" + text);
}

/**
 *	Could be improved:
 *		- Nick already in use (numeric 433) and wrong password (464) are ignored.
 */
void 			BotBonus::handleLine(const std::string& line) {
	std::string	sender;
	std::string	target;
	std::string	text;

	if (!parsePrivmsg(line, sender, target, text))
		return;
	if (target == _nick)
		handleCommand(sender, text);
}

/**
 * 
 */
bool 			BotBonus::parsePrivmsg(const std::string& line, std::string& sender, std::string& target, std::string& text) const {

	if (line.empty() || line[0] != ':')
		return (false);

	std::string::size_type	prefixEnd	= line.find(' ');

	if (prefixEnd == std::string::npos)
		return (false);

	const std::string		keyword		= " PRIVMSG ";

	if (line.compare(prefixEnd, keyword.size(), keyword) != 0)
		return (false);

	std::string::size_type	targetStart	= prefixEnd + keyword.size();
	std::string::size_type	targetEnd	= line.find(' ', targetStart);

	if (targetEnd == std::string::npos || line.compare(targetEnd, 2, " :") != 0)
		return (false);

	target = line.substr(targetStart, targetEnd - targetStart);
	text = line.substr(targetEnd + 2);
	sender = line.substr(1, prefixEnd - 1);

	std::string::size_type	bang		= sender.find('!');

	if (bang != std::string::npos)
		sender.erase(bang);
	return (true);
}

/* ------------------------------------------------------------------------ */

/* ----------------------         COMMANDS           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *	Could be improved:
 *		- add HELP / STATUS and the CTCP branch for uploads [UPLOAD].
 */
void 			BotBonus::handleCommand(const std::string& sender, const std::string& text) {
	std::string::size_type	space = text.find(' ');
	std::string 			command = text.substr(0, space);

	std::string 			argument;

	if (space != std::string::npos) {
		std::string::size_type start = text.find_first_not_of(' ', space);
		if (start != std::string::npos)
			argument = text.substr(start);
	}

	for (std::size_t i = 0; i < command.size(); ++i)
		command[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(command[i])));

	if (command == "LIST")
		commandList(sender);
	else if (command == "GET")
		commandGet(sender, argument);
	else
		sendMessage(sender, "Commands: LIST, GET <file>");
}

/**
 * 
 */
void 			BotBonus::commandList(const std::string& sender) {
	DIR* directory = ::opendir(_directory.c_str());

	if (directory == NULL) {
		sendMessage(sender, "Cannot read the file directory.");
		return;
	}

	bool found = false;

	for (struct dirent* entry = ::readdir(directory); entry != NULL; entry = ::readdir(directory)) {
		std::string name = entry->d_name;
		if (isSafeName(name) && isRegularFile(pathFor(name)))
		{
			sendMessage(sender, name);
			found = true;
		}
	}
	::closedir(directory);

	if (!found)
		sendMessage(sender, "No files available.");
}

/**
 * 
 */
void 			BotBonus::commandGet(const std::string& sender, const std::string& fileName) {

	if (fileName.empty()) {
		sendMessage(sender, "Usage: GET <file>");
		return;
	}

	if (!isSafeName(fileName) || !isRegularFile(pathFor(fileName))) {
		sendMessage(sender, "No such file.");
		return;
	}

	try {
		DccSender transfer(pathFor(fileName));

		if (transfer.size() == 0) {
			sendMessage(sender, "That file is empty.");
			return;
		}

		std::ostringstream	offer;

		unsigned short		port 		= transfer.listenOnFreePort();
		std::string 		wireName 	= fileName;
		const char 			ctcp		= '\x01';

		std::replace(wireName.begin(), wireName.end(), ' ', '_');
		offer << ctcp << "DCC SEND " << wireName << " " << localIp() << " " << port << " " << transfer.size() << ctcp;
		sendMessage(sender, offer.str());

		if (!transfer.waitForPeer(ACCEPT_TIMEOUT_SEC))
			sendMessage(sender, "You did not accept the transfer in time.");
		else if (transfer.sendFile())
			sendMessage(sender, "Sent " + fileName + ".");
		else
			sendMessage(sender, "The transfer of " + fileName + " failed.");
	}
	catch (const std::runtime_error& error) {
		sendMessage(sender, std::string("Cannot send the file: ") + error.what());
	}
}

/* ------------------------------------------------------------------------ */

/* ----------------------          UTILITY           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
unsigned long	BotBonus::localIp() const {
	struct sockaddr_in address;
	socklen_t length = sizeof(address);

	if (::getsockname(_serverFd, reinterpret_cast<struct sockaddr*>(&address), &length) == -1)
		throw std::runtime_error("getsockname() failed");
	return ntohl(address.sin_addr.s_addr);
}

/**
 * 
 */
std::string		BotBonus::pathFor(const std::string& fileName) const {
	return (_directory + "/" + fileName);
}

/**
 * 
 */
bool			BotBonus::isSafeName(const std::string& fileName) {
	if (fileName.empty() || fileName[0] == '.')
		return (false);
	for (std::size_t i = 0; i < fileName.size(); ++i) {
		unsigned char c = static_cast<unsigned char>(fileName[i]);
		if (c == '/' || c < 32 || c == 127)
			return (false);
	}
	return (true);
}

/**
 * 
 */
bool			BotBonus::isRegularFile(const std::string& path) {
	struct stat info;

	return ::stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

/* ------------------------------------------------------------------------ */

/* ----------------------        MAIN PROGRAM        ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
void			BotBonus::run() {

	connectToServer();
	registerOnServer();

	std::cout << "[BotBonus] connected as " << _nick << std::endl;

	std::string line;
	while (readLine(line))
		handleLine(line);

	std::cout << "[BotBonus] the server closed the connection" << std::endl;
}


/**
 *	Could be improved:
 * 		- Also handle SIGINT/SIGTERM to quit from IRC cleanly;
 */
int				main(int argc, char** argv) {

	if (argc < 4 || argc > 6) {
		std::cerr << "usage: ./BotBonus <host> <port> <password> [nick] [storage_dir]" << std::endl;
		return (1);
	}

	std::string directory	=	"./botfiles";
	std::string	nick		=	"BotBonus";

	if (argc > 4)
		nick = argv[4];

	if (argc > 5)
		directory = argv[5];

	std::signal(SIGPIPE, SIG_IGN);

	try {
		BotBonus bot(argv[1], argv[2], argv[3], nick, directory);
		bot.run();
	}
	catch (const std::exception& error) {
		std::cerr << "[BotBonus] ERROR: " << error.what() << std::endl;
		return (1);
	}
	return (0);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            END             ---------------------- */

/* ------------------------------------------------------------------------ */