#ifndef ACOMMAND_HPP
# define ACOMMAND_HPP

# include "Message.hpp"
# include "Socket.hpp"
# include "Channel.hpp"
# include "Server.hpp"

# include <sstream>
# include <iomanip>
# include <vector>

# include <cstdlib>
# include <climits>

/**
 *	Could be improved:
 *		-	Instead of making commands be child objects they can be private functions,
 *			this way we dont create an object each time we want to execute a command and
 *			we can reuse other commands to execute complex ones, INVITE using PRIVMSG to
 *			send replies instead of manually creating replies each time.
 */
class	ACommand {

	typedef const std::vector<std::string>	Parameters;

    protected:

		const Message						&_message;
		Parameters							&_args;

											ACommand(const Message &message);

    public:
 
		static void							exe(const Message &msg, Server &server, Socket &client);
		static  std::vector<std::string>	split(const std::string &str, char sep);
        
		virtual void    					execute(Server &data, Socket &client) = 0;

        virtual 							~ACommand() {}

};

/**
 * 
 */
class	CapCommand : public ACommand {

    private:

		void    end(Server &data, Socket &client);

    public:

				CapCommand(const Message &message);

        void    execute(Server &data, Socket &client);

};

/**
 * 
 */
class	PassCommand : public ACommand {

    public:

				PassCommand(const Message &message);

        void    execute(Server &data, Socket &client);

};

/**
 * 
 */
class	UserCommand : public ACommand {

    public:

				UserCommand(const Message &message);

        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
class	NickCommand : public ACommand {
    
    private:

        bool    isValidNick(const std::string &nick);
        void    saveNickname(const std::string &nick, Server &data, Socket &client);

    public:
				NickCommand(const Message &message);

        void    execute(Server &data, Socket &client);

};

/**
 * 
 */
class	JoinCommand : public ACommand {

    private:

        void    addClientAsMember(Channel &channel, Socket &client);
        void    verifyChannelLimit(Channel &channel);
        void    verifyChannelInviteOnly(Channel &channel, Socket &client);
        void    verifyChannelKey(std::string &key, Channel &channel);
        void    joinChannel(std::string &channelName, Server &data, Socket &client);
        void    joinChannel(std::string &channelName, std::string &channelKey, Server &data, Socket &client);

    public:

				JoinCommand(const Message &message);

        void    execute(Server &data, Socket &client);

};

/**
 * 
 */
class	PrivmsgCommand : public ACommand {

	private:

		void		sendMessage(std::string &target, Socket &client, Server &data);

    public:

					PrivmsgCommand(const Message &message);

        void		execute(Server &data, Socket &client);

};

/**
 * 
 */
class	QuitCommand : public ACommand {

    public:

				QuitCommand(const Message &message);

        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
class	TopicCommand : public ACommand {

    public:

				TopicCommand(const Message &message);

        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
class 	ModeCommand : public ACommand {

    public:
    

				ModeCommand(const Message &message);
        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
class	KickCommand : public ACommand {

    public:

				KickCommand(const Message &message);

        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
class	InviteCommand : public ACommand {

    public:

				InviteCommand(const Message &message);

        void	execute(Server &data, Socket &client);

};

/**
 * 
 */
/* class	PartCommand : public ACommand {

    public:

				PartCommand(const Message &message);

        void	execute(Server &data, Socket &client);

}; */

/**
 * 
 */
/* class	WhoCommand : public ACommand {

	public:

				WhoCommand(const Message &message);

		void	execute(Server &data, Socket &client);
}; */

#endif
