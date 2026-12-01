#ifndef BOTBONUS_HPP
#define BOTBONUS_HPP

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <cctype>
#include <csignal>
#include <cstring>

#include <arpa/inet.h>
#include <dirent.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <string>

/**
 *	Could be improved:
 *		- Answer PING during transfers [implement poll()]
 *		- Several users at once
 *		- Upload files (user -> bot) using a DccReciever class (mirror of DccSender)
 *   	- Nick already taken (433) ......... handleLine
 *   	- More commands (HELP, STATUS) ..... handleCommand
 *   	- Clean shutdown on Ctrl+C ......... signal handler in main()
 */
class BotBonus {

	public:
		
		enum			Limits {
			ACCEPT_TIMEOUT_SEC = 30
		};

						BotBonus(const std::string& host, const std::string& port, const std::string& password, const std::string& nick, const std::string& directory);
						~BotBonus();

		void			run();

	private:
	
		std::string 	_host;
		std::string 	_port;
		std::string 	_password;
		std::string 	_nick;
		std::string 	_directory;
		std::string 	_inputBuffer;
		
		int 			_serverFd;

						BotBonus(const BotBonus& other);
		BotBonus&		operator=(const BotBonus& other);

		void			connectToServer();
		void			registerOnServer();

		bool			readLine(std::string& line);
		void			sendLine(const std::string& line);
		void			sendMessage(const std::string& target, const std::string& text);
		void			handleLine(const std::string& line);

		bool			parsePrivmsg(const std::string& line, std::string& sender, std::string& target, std::string& text) const;
		void			handleCommand(const std::string& sender, const std::string& text);

		void			commandList(const std::string& sender);
		void			commandGet(const std::string& sender, const std::string& fileName);

		unsigned long	localIp() const;
		std::string		pathFor(const std::string& fileName) const;

		static bool		isSafeName(const std::string& fileName);
		static bool		isRegularFile(const std::string& path);
};

#endif
