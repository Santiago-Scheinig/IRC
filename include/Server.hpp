#ifndef SERVER_HPP
# define SERVER_HPP

# ifndef SERVER_NAME
#  define SERVER_NAME "irc.42.com"
# endif

# include "Config.hpp"
# include "Socket.hpp"
# include "Channel.hpp"
# include "Replies.hpp"
# include "ServerException.hpp"
# include "ClientException.hpp"

# include <set>
# include <map> 
# include <vector>
# include <fstream>

# include <cerrno>
# include <cstring>

# include <poll.h>
# include <fcntl.h>
# include <unistd.h>
# include <sys/socket.h>
# include <sys/types.h>
# include <arpa/inet.h>
# include <netinet/in.h>

/**
 * 
 */
class Server {

	private:

		struct pollfd						_pollFD;
		int									_spareFD;

		const int 							_port;
		const std::string					_password;

		std::map<int , Socket *>			_clientArr;
		std::map<std::string, Channel *>	_channelArr;

											Server(const Server &copy);
											Server& operator=(const Server &copy);

		int 								initSocket() const;
		int 								initAddr(const int serverFD) const;
		void								initFDS(const int serverFD);
//		void								initWelcomeChannel();

		void 								addNewClient();
		int									acceptClient(struct sockaddr_in &address);
		void 								manageClient(Socket &client, short revents);
		void 								deleteClient(std::map<int, Socket*>::iterator client_it);
		void 								reapClosing();
	
	public:
	
											Server(Config init);
											~Server();

		void 								run();
		bool 								matchPassword(const std::string &pass) const throw();


		Channel 							&newChannel(const std::string &name);
		Channel 							&findChannel(const std::string &name) const;
		void 								deleteChannel(std::map<std::string, Channel *>::iterator client_it);

		std::map<std::string, Channel *>	findChannelsFromClient(const Socket &client);
		Socket 								&findClient(const std::string &nickname) const;
		void 								removeClientFromChannels(Socket &client);
		void								removeClientFromChannels(Socket &client, std::string broadcastReply, bool includeClient);

};

#endif
