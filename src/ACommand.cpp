#include "ACommand.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------         ACOMMAND           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
				ACommand::ACommand(Message &message) 
					:	_message(message),
						_args(messagge.getParams()) {}

/* ------------------------------------------------------------------------ */

/* ----------------------            CAP             ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		CapCommand::CapCommand(Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    CapCommand::end(Socket &client) {
	if (!client.getUsername().empty() && !client.getNickname().empty()
    &&  client.hasPass() && !client.isRegistered()) {
        client.setRegistered(true);
        client.queueOutput(client.newReply(Socket::RPL_WELCOME, client.getNickname() + "!" + client.getUsername() + "@" SERVER_NAME));
        client.queueOutput(client.newReply(Socket::RPL_YOURHOST, SERVER_NAME));
        client.queueOutput(client.newReply(Socket::RPL_CREATED, "2026"));
        client.queueOutput(client.newReply(Socket::RPL_MYINFO, SERVER_NAME " 1.0\n" "[MODE Client]: \n[MODE Channel]: +/-i, +/-t, +/-k, +/-o, +/-l"));
    	
		throw CliExc::CliExc(": client successfully registered\r\n");
    }
}

/**
 * 
 */
void    CapCommand::execute(Server &data, Socket &client) {
	if (_args.empty())
		throw CliExc::CliExc(Socket::RPL_NEEDMOREPARAMS, "(usage) CAP <parameter>");

	std::string			target = "*";
	const std::string	subcommand = _args[0];

	if (!client.getNickname().empty())
		target = client.getNickname();

	if (subcommand == "LS")
		throw CliExc::CliExc(Socket::RPL_NON_NUMERIC, "CAP " + target + " LS:");

	if (subcommand == "LIST")
		throw CliExc::CliExc(Socket::RPL_NON_NUMERIC, "CAP " + target + " LIST:");

	if (subcommand == "REQ")
		throw CliExc::CliExc(Socket::RPL_NON_NUMERIC, "CAP " + target + " NAK:");

	if (subcommand == "END")
		end(client);

	throw CliExc::CliExc(Socket::RPL_INVALIDCAP, "Enabled CAP arguments: LS - LIST - REQ - END");
}

/* ------------------------------------------------------------------------ */

/* ----------------------            PASS            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		PassCommand::PassCommand(Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    PassCommand::execute(Server &data, Socket &client) {

    if (client.isRegistered())
        throw CliExc::CliExc(Socket::RPL_ALREADYREGISTERED, "");
    else if (_args.empty() || _args[0].empty()) {
        throw CliExc::CliExc(Socket::RPL_NEEDMOREPARAMS, "Not enough parameters");
    }
    else if (server.matchPassword(p[0])) {
        client.setPass(true);
        throw CliExc::CliExc("client password match server password");
    }
    else {
        throw CliExc::CliExc(Socket::RPL_PASSMISMATCH, "");
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------            USER            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		UserCommand::UserCommand(Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    UserCommand::execute(Server &data, Socket &client) {

    if (client.isRegistered())
        throw CliExc::CliExc(Socket::RPL_ALREADYREGISTERED, "");

    if (_args.size() < 3)
        throw CliExc::CliExc(Socket::RPL_NEEDMOREPARAMS, "(usage) USER <username>");

    client.setUsername(_args[0]);

    std::string realname;

    if (msg.hasTrailing())
        realname = msg.getTrailing();
    else
        realname = _args[2];

    client.setRealname(realname);
    throw CliExc::CliExc("client user changed successfully");
}


/* ------------------------------------------------------------------------ */

/* ----------------------            NICK            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		NickCommand::NickCommand(Message &message)
			:	ACommand(message) {}

/**
 * 
 */
bool    NickCommand::isValidNick(const std::string &nick) {
    if (nick.empty() || nick.size() > 9 || nick[0] == '#' || nick[0] == ':' || nick[0] == '&')
        return (false);

    for (std::string::size_type i = 0; i < nick.size(); ++i) {
        char    c = nick[i];

        if (!(isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '[' || c == ']' || c == '\\' || c == '`' || c == '^' || c == '{' || c == '}'))
            return (false);
    }

    return (true);
}

/**
 * 
 */
void    NickCommand::saveNickname(const std::string &nick, Server &data, Socket &client) {
	std::string	oldPrefix = (":" + client.getNickname() + "!" + client.getUsername() + "@" + client.getIP());

    client.setNickname(nick);
    if (client.isRegistered()) {
        std::string                         reply = oldPrefix + " NICK :" + nick;
        std::map<std::string, Channel *>    channelArr= server.findChannelsFromClient(client);
        
        if (channelArr.empty())
            return;
        for (std::map<std::string, Channel *>::iterator it = channelArr.begin(); it != channelArr.end(); ++it)
		    	it->second->broadcast(reply, client, false);
        client.queueOutput(reply);
    }
}

/**
 * 
 */
void    NickCommand::execute(Server &data, Socket &client) {

    if (_args.empty())
        throw CliExc::CliExc(Socket::RPL_NONICKNAMEGIVEN, "(usage) NICK <nickname>");

    const std::string	nick = _args[0];

    if (!isValidNick(nick))
        throw CliExc::CliExc(Socket::RPL_ERRONEUSNICKNAME, nick);

    Socket      &existing = server.findClient(nick);

    if (existing != &client) {
        throw CliExc::CliExc(Socket::RPL_NICKNAMEINUSE, nick);
    }

    saveNickname(nick, server, client);
    throw CliExc::CliExc("client nickname changed successfully");
}


/* ------------------------------------------------------------------------ */

/* ----------------------            JOIN            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		JoinCommand::JoinCommand(Message &message)
			:	ACommand(message) {}

/**
 * Could be improved: add channel.getMemberList() function to get a string of members.
 */
void    JoinCommand::addClientAsMember(Channel &channel, Socket &client) {
    channel.addClientAsMember(client, channel.empty());
    
    
    channel.broadcast(client, "JOIN " + channel.getName(), false);
    if (channel.getTopic().empty())
        client.queueOutput(client.newReply(Socket::RPL_NOTOPIC, ""));
    else
        client.queueOutput(client.newReply(Socket::RPL_TOPIC, channel.getTopic()));
    client.queueOutput(client.newReply(Socket::RPL_NAMREPLY, "channel.getMemberList()"));
    client.queueOutput(client.newReply(Socket::RPL_ENDOFNAMES, "End of /NAMES list"));
    throw CliExc::CliExc("client successfully join as member of " + channel.getName());
}

/**
 * 
 */
void    JoinCommand::verifyChannelInviteOnly(Channel &channel, Socket &client) {
    if (channel.isInviteOnly() && !channel.isClientInvited(client))
        throw CliExc::CliExc(Socket::RPL_INVITEONLYCHAN, "");
}
 
/**
 * 
 */
void    JoinCommand::verifyChannelLimit(Channel &channel, Socket &client) {
    size_t  limit = channel.getLimit();

    if (limit > 0 && channel.getMemberCount() == limit)
        throw CliExc::CliExc(client.newReply(Socket::RPL_CHANNELISFULL, ""));
}

/**
 * 
 */
void    JoinCommand::verifyChannelKey(std::string &key, Channel &channel, Socket &client) {
    if (!channel.getKey().empty())
        if (key.empty() || channel.getKey() != key)
            throw CliExc::CliExc(Socket::RPL_BADCHANNELKEY, "");
}

/**
 * 
 */
void    JoinCommand::joinChannel(std::string &channelName, std::string &channelKey, Server &data, Socket &client) {
        if (channelName[0] != '#' && channelName[0] != '&')
            throw CliExc::CliExc(Socket::RPL_NOSUCHCHANNEL, channelName);

        Channel &channel = server.newChannel(channelName);

        if (channel.isClientMember(client))
            throw CliExc::CliExc(Socket::RPL_USERONCHANNEL, channelName); 
        verifyChannelInviteOnly(channel, client);
        verifyChannelLimit(channel, client);
        verifyChannelKey(channelKey, channel, client);
        addClientAsMember(channel, client);
}

/**
 * 
 */
void    JoinCommand::joinChannel(std::string &channelName, Server &data, Socket &client) {
        std::string key;

        if (channelName[0] != '#' && channelName[0] != '&')
            throw CliExc::CliExc(Socket::RPL_NOSUCHCHANNEL, channelName);

        Channel &channel = server.newChannel(channelName);

        if (!channel.isClientMember(client))
            throw CliExc::CliExc(Socket::RPL_USERONCHANNEL, channelName); 
        verifyChannelInviteOnly(channel, client);
        verifyChannelLimit(channel, client);
        verifyChannelKey(key, channel, client);
        addClientAsMember(channel, client);
}

/**
 * 
 */
void    JoinCommand::execute(Server &data, Socket &client) {
    if (_args.empty())
        throw CliExc::CliExc(Socket::ERR_NEEDMOREPARAMS, "(usage) JOIN [<channel>{,<channel}] [<key>{,<key>}");

    if (_args[0] == "0") {
        server.removeClientFromChannels(client);
        throw CliExc::CliExc("client parted all channels");
    }

    std::vector<std::string> channels = CommandRegistry::split(_args[0], ',');

    if (!_args[1].empty()) {
        std::vector<std::string> keys = CommandRegistry::split(p[1], ',');
        
        for (std::vector<std::string>::iterator c_it = channels.begin(); c_it != channels.end(); ++c_it) {
            for (std::vector<std::string>::iterator k_it = keys.begin(); k_it != keys.end(); k_it++) {
                joinChannel((*c_it), (*k_it), server, client);
            }
        }
    }
    else {
        for (std::vector<std::string>::iterator c_it = channels.begin(); c_it != channels.end(); ++c_it) {
            joinChannel((*c_it), server, client);
        }
    }
}
