#include "ACommand.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------         ACOMMAND           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
							ACommand::ACommand(const Message &message) 
								:	_message(message),
									_args(message.getParams()) {}

/* ----------------------          DISPATCH          ---------------------- */

/**
 *	Could be improved: 
 *		-	Code modularization;
 */
void 						ACommand::exe(const Message &msg, Server &server, Socket &client) {
    const std::string &cmd = msg.getCommand();

    if (cmd == "CAP") {
        CapCommand command(msg);
        command.execute(server, client);
    }
    else if (cmd == "PASS") {
        PassCommand command(msg);
        command.execute(server, client);
    }
    else if (cmd == "NICK") {
        NickCommand command(msg);
        command.execute(server, client);
    }
    else if (cmd == "USER") {
        UserCommand command(msg);
        command.execute(server, client);
    }
    else {
        if (!client.hasPass())
			throw CliExc(RPL_PASSMISMATCH, "You need to instert the server password to proceed. (usage) PASS <password>");
		if (!client.isRegistered())
			throw CliExc(RPL_NOTREGISTERED, "You need to register to proceed. (usage) CAP END [after USER, NICK and PASS (if needed)]");
        if (cmd == "JOIN") {
            JoinCommand command(msg);
            command.execute(server, client);
        }
        // else if (cmd == "PART") {
        //     PartCommand command(msg);
        //     command.execute(server, client);
        // }
        // else if (cmd == "WHO") {
        //     WhoCommand command;
        //     command.execute(server, client);
        // }
        else if (cmd == "PRIVMSG") {
            PrivmsgCommand command(msg);
            command.execute(server, client);
        }
        else if (cmd == "QUIT") {
            QuitCommand command(msg);
            command.execute(server, client);
        }
        else if (cmd == "TOPIC") {
            TopicCommand command(msg);
            command.execute(server, client);
        }
        else if (cmd == "MODE") {
            ModeCommand command(msg);
            command.execute(server, client);
        }
        else if (cmd == "KICK") {
            KickCommand command(msg);
            command.execute(server, client);
        }
        else if (cmd == "INVITE") {
            InviteCommand command(msg);
            command.execute(server, client);
        }
        else {
			throw CliExc(RPL_UNKNOWNCOMMAND, cmd, "");
        }
    }
}

/* ----------------------          UTILITY           ---------------------- */

/**
 *	Could be improved:
 * 		- 	Implement a library for c++98 dedicated to std::string 
 * 			auxiliar parser functions. 
 */
std::vector<std::string>	ACommand::split(const std::string &str, char sep) {
    std::vector<std::string>    result;
    std::stringstream           ss(str);
    std::string                 item;

    while (std::getline(ss, item, sep))
        if (!item.empty())
            result.push_back(item);

    return (result);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            CAP             ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		CapCommand::CapCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    CapCommand::end(Server &data, Socket &client) {
	if (!client.getUsername().empty() && !client.getNickname().empty()
    &&  client.hasPass() && !client.isRegistered()) {
        client.setRegistered(true);
        client.queueOutput(client.newReply(RPL_WELCOME, "", client.getNickname() + "!" + client.getUsername() + "@" SERVER_NAME));
        client.queueOutput(client.newReply(RPL_YOURHOST, "", SERVER_NAME));
        client.queueOutput(client.newReply(RPL_CREATED, "", "2026"));
        client.queueOutput(client.newReply(RPL_MYINFO, SERVER_NAME " 1.0", ""));
		try {
			Channel &welcome = data.findChannel("#Welcome");
			welcome.addClientAsMember(client, false);
			welcome.broadcast(client, "JOIN " + welcome.getName(), true);
			client.queueOutput(client.newReply(RPL_NOTOPIC, welcome.getName(), ""));
			client.queueOutput(client.newReply(RPL_NAMREPLY, "= " + welcome.getName(), welcome.getMemberList()));
 	 		client.queueOutput(client.newReply(RPL_ENDOFNAMES, welcome.getName(), ""));
			client.queueOutput(client.newReply(RPL_TOPIC, welcome.getName(), welcome.getTopic()));
		}
		catch (const CliExc	&e) {
			std::cerr << e.what() << std::endl;
			throw CliExc("client failed to join #Welcome");
		}
		throw CliExc("client successfully registered\r\n");
    }
}

/**
 * 
 */
void    CapCommand::execute(Server &data, Socket &client) {
	
	(void) data;

	if (_args.empty())
		throw CliExc(RPL_NEEDMOREPARAMS, "(usage) CAP <parameter>");

	std::string			target = "*";
	const std::string	subcommand = _args[0];

	if (!client.getNickname().empty())
		target = client.getNickname();

	if (subcommand == "LS")
		throw CliExc(RPL_NON_NUMERIC, "CAP " + target + " LS:");

	if (subcommand == "LIST")
		throw CliExc(RPL_NON_NUMERIC, "CAP " + target + " LIST:");

	if (subcommand == "REQ")
		throw CliExc(RPL_NON_NUMERIC, "CAP " + target + " NAK:");

	if (subcommand == "END")
		end(data, client);

	throw CliExc(RPL_INVALIDCAP, "Enabled CAP arguments: LS - LIST - REQ - END");
}

/* ------------------------------------------------------------------------ */

/* ----------------------            PASS            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		PassCommand::PassCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    PassCommand::execute(Server &data, Socket &client) {

    if (client.isRegistered())
        throw CliExc(RPL_ALREADYREGISTERED, "");
    else if (_args.empty() || _args[0].empty()) {
        throw CliExc(RPL_NEEDMOREPARAMS, "Not enough parameters");
    }
    else if (data.matchPassword(_args[0])) {
        client.setPass(true);
        throw CliExc("client password match server password");
    }
    else {
        throw CliExc(RPL_PASSMISMATCH, "");
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------            USER            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		UserCommand::UserCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    UserCommand::execute(Server &data, Socket &client) {

	(void) data;

    if (client.isRegistered())
        throw CliExc(RPL_ALREADYREGISTERED, "");

    if (_args.size() < 3)
        throw CliExc(RPL_NEEDMOREPARAMS, "(usage) USER <username>");

    client.setUsername(_args[0]);

    std::string realname;

    if (_message.hasTrailing())
        realname = _message.getTrailing();
    else
        realname = _args[2];

    client.setRealname(realname);
    throw CliExc("client user changed successfully");
}


/* ------------------------------------------------------------------------ */

/* ----------------------            NICK            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		NickCommand::NickCommand(const Message &message)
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
        std::map<std::string, Channel *>    channelArr= data.findChannelsFromClient(client);
        
        if (channelArr.empty())
            return;
        for (std::map<std::string, Channel *>::iterator it = channelArr.begin(); it != channelArr.end(); ++it)
		    	it->second->broadcast(client, reply, false);
        client.queueOutput(reply);
    }
}

/**
 * 
 */
void    NickCommand::execute(Server &data, Socket &client) {

    if (_args.empty())
        throw CliExc(RPL_NONICKNAMEGIVEN, "(usage) NICK <nickname>");

    const std::string	nick = _args[0];

    if (!isValidNick(nick)) {
		throw CliExc(RPL_ERRONEUSNICKNAME, nick);
	}

	try {
		data.findClient(nick);
	}
    catch (const CliExc	&e) {
		saveNickname(nick, data, client);
	    throw CliExc("client nickname changed successfully");
    }
	throw CliExc(RPL_NICKNAMEINUSE, nick);
}


/* ------------------------------------------------------------------------ */

/* ----------------------            JOIN            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		JoinCommand::JoinCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void    JoinCommand::addClientAsMember(Channel &channel, Socket &client) {
    channel.addClientAsMember(client, channel.empty());
    
    channel.broadcast(client, "JOIN " + channel.getName(), true);
    if (channel.getTopic().empty())
        client.queueOutput(client.newReply(RPL_NOTOPIC, channel.getName(), ""));
    else {
		client.queueOutput(client.newReply(RPL_TOPIC, channel.getName(), channel.getTopic()));
	}

    client.queueOutput(client.newReply(RPL_NAMREPLY, "= " + channel.getName(), channel.getMemberList()));
    client.queueOutput(client.newReply(RPL_ENDOFNAMES, channel.getName(), ""));
    throw CliExc("client successfully join as member of " + channel.getName());
}

/**
 * 
 */
void    JoinCommand::verifyChannelInviteOnly(Channel &channel, Socket &client) {
    if (channel.isInviteOnly() && !channel.isClientInvited(client))
        throw CliExc(RPL_INVITEONLYCHAN, channel.getName(), "");
}
 
/**
 * 
 */
void    JoinCommand::verifyChannelLimit(Channel &channel) {
    size_t  limit = channel.getLimit();

    if (limit > 0 && channel.getMemberCount() >= limit)
        throw CliExc(RPL_CHANNELISFULL, channel.getName(), "");
}

/**
 * 
 */
void    JoinCommand::verifyChannelKey(std::string &key, Channel &channel) {
    if (!channel.getKey().empty())
        if (key.empty() || channel.getKey() != key)
            throw CliExc(RPL_BADCHANNELKEY, channel.getName(), "");
}

/**
 * 
 */
void    JoinCommand::joinChannel(std::string &channelName, std::string &channelKey, Server &data, Socket &client) {
        if (channelName[0] != '#' && channelName[0] != '&')
            throw CliExc(RPL_NOSUCHCHANNEL, channelName, "");

        Channel &channel = data.newChannel(channelName);

        if (channel.isClientMember(client))
            throw CliExc(RPL_USERONCHANNEL, client.getNickname() + " " + channelName, ""); 
        verifyChannelInviteOnly(channel, client);
        verifyChannelLimit(channel);
        verifyChannelKey(channelKey, channel);
        addClientAsMember(channel, client);
}

/**
 * 
 */
void    JoinCommand::joinChannel(std::string &channelName, Server &data, Socket &client) {
        std::string key;

        if (channelName[0] != '#' && channelName[0] != '&')
            throw CliExc(RPL_NOSUCHCHANNEL, channelName);

        Channel &channel = data.newChannel(channelName);

        if (channel.isClientMember(client))
            throw CliExc(RPL_USERONCHANNEL, channelName); 
        verifyChannelInviteOnly(channel, client);
        verifyChannelLimit(channel);
        verifyChannelKey(key, channel);
        addClientAsMember(channel, client);
}

/**
 * 
 */
void 	JoinCommand::execute(Server &data, Socket &client) {
    if (_args.empty())
        throw CliExc(RPL_NEEDMOREPARAMS, "JOIN", "(usage) JOIN [<channel>{,<channel>}] [<key>{,<key>}]");

    if (_args[0] == "0") {
        data.removeClientFromChannels(client);
        throw CliExc("client parted all channels");
    }

    std::vector<std::string> channels = ACommand::split(_args[0], ',');

    if (_args.size() > 1 && !_args[1].empty()) {
        std::vector<std::string> keys = ACommand::split(_args[1], ',');

        for (size_t i = 0; i < channels.size(); ++i) {
            if (i < keys.size())
                joinChannel(channels[i], keys[i], data, client);
            else
                joinChannel(channels[i], data, client);
        }
    }
    else {
        for (size_t i = 0; i < channels.size(); ++i)
            joinChannel(channels[i], data, client);
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------          PRIVMSG           ---------------------- */

/* ------------------------------------------------------------------------ */

		PrivmsgCommand::PrivmsgCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void	PrivmsgCommand::sendMessage(std::string &target, Socket &client, Server &data) {
	std::string reply = "PRIVMSG " + target + " :" + _message.getTrailing();

	if ((target)[0] == '#' || (target)[0] == '&') {
		Channel &channel = data.findChannel(target);

		if (!channel.isClientMember(client)) {
			client.queueOutput(client.newReply(RPL_CANNOTSENDTOCHAN, target, ""));
			return;
		}

		channel.broadcast(client, reply, false);
	}
	else {
		Socket &targetClient = data.findClient(target);

		std::string	replyClient = (":" + client.getNickname() + "!" + client.getUsername() + "@" + client.getIP());

		replyClient += " " + reply + "\r\n";
		targetClient.queueOutput(replyClient);
	}
}

/**
 * 
 */
void	PrivmsgCommand::execute(Server &data, Socket &client) {

    if (_args.empty())
        throw CliExc(RPL_NORECIPIENT, "(usage) PRIVMSG <target> [:message]");

    if (!_message.hasTrailing() || _message.getTrailing().empty())
		throw CliExc(RPL_NOTEXTTOSEND, "(usage) PRIVMSG <target> [:message]");

    std::vector<std::string> targets = ACommand::split(_args[0], ',');

    for (std::vector<std::string>::iterator it = targets.begin(); it != targets.end(); ++it) {
        sendMessage((*it), client, data);
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------            QUIT            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		QuitCommand::QuitCommand(const Message &message)
			: 	ACommand(message) {}

/**
 * 
 */
void	QuitCommand::execute(Server &data, Socket &client) {
    std::string reason = "Client Quit";

    if (_message.hasTrailing()) {
		reason = _message.getTrailing();
	}

	std::string reply = "Closing link: " + client.getNickname() + "(QUIT: " + reason + ")";

    data.removeClientFromChannels(client, "QUIT :" + reason, false);
    client.setClosing();
    throw CliExc(RPL_ERROR, reply);
}

/* ------------------------------------------------------------------------ */

/* ----------------------           TOPIC            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		TopicCommand::TopicCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void	TopicCommand::execute(Server &data, Socket &client) {
    
    if (_args.empty())
        throw CliExc(RPL_NEEDMOREPARAMS, "TOPIC", "(usage) TOPIC <channel> [:topic]");

    Channel &channel = data.findChannel(_args[0]);

    if (!channel.isClientMember(client))
        throw CliExc(RPL_NOTONCHANNEL, _args[0], "");

    if (!_message.hasTrailing()) {
        if (channel.getTopic().empty())
            client.queueOutput(client.newReply(RPL_NOTOPIC, channel.getName(), ""));
        else
            client.queueOutput(client.newReply(RPL_TOPIC, channel.getName(), channel.getTopic()));
		return;
    }

    if (channel.isTopicRestricted() && !channel.isClientOperator(client))
        throw CliExc(RPL_CHANOPRIVSNEEDED, _args[0], "");

    channel.setTopic(_message.getTrailing());

    std::string reply = "TOPIC " + _args[0] + " :" + _message.getTrailing();

    channel.broadcast(client, reply, true);
    throw CliExc("client changed topic to " + _message.getTrailing() + " of " + channel.getName());
}

/* ------------------------------------------------------------------------ */

/* ----------------------            KICK            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
		KickCommand::KickCommand(const Message &message)
			:	ACommand(message) {}

/**
 * 
 */
void	KickCommand::execute(Server &data, Socket &client) {

    if (_args.size() < 2)
        throw CliExc(RPL_NEEDMOREPARAMS, "KICK", "(usage) KICK <channel> <nickname> [:reason]");

    Channel &channel = data.findChannel(_args[0]);

    if (!channel.isClientMember(client))
        throw CliExc(RPL_NOTONCHANNEL, _args[0], "");

    if (!channel.isClientOperator(client))
        throw CliExc(RPL_CHANOPRIVSNEEDED, _args[0], "");

    Socket &target = data.findClient(_args[1]);

    if (!channel.isClientMember(target) || target.getNickname() == client.getNickname())
        throw CliExc(RPL_USERNOTINCHANNEL, target.getNickname() + " " + _args[0], "");

    std::string reason = client.getNickname();
    
    if (_message.hasTrailing())
        reason = _message.getTrailing();

    std::string reply = "KICK " + _args[0] + " " + _args[1] + " :" + reason;

    channel.broadcast(client, reply, true);
    channel.removeClientAsMember(target);
}

/* ------------------------------------------------------------------------ */

/* ----------------------           INVITE           ---------------------- */

/* ------------------------------------------------------------------------ */

		InviteCommand::InviteCommand(const Message &message)
			: ACommand(message) {}

/**
 * 
 */
void	InviteCommand::execute(Server &data, Socket &client) {
        
    if (_args.size() < 2)
        throw CliExc(RPL_NEEDMOREPARAMS, "INVITE", "(usage) INVITE <nickname> <channel>");

    Socket  &target = data.findClient(_args[0]);
    Channel &channel = data.findChannel(_args[1]);

    if (!channel.isClientMember(client)) {
		throw CliExc(RPL_NOTONCHANNEL, channel.getName(), "");
	}

    if (channel.isClientMember(target)) {
		throw CliExc(RPL_USERONCHANNEL, _args[0] + " " + channel.getName(), "");
	}

	if (channel.isInviteOnly() && !channel.isClientOperator(client)) {
		throw CliExc(RPL_CHANOPRIVSNEEDED, channel.getName(), "");
	}
	
	channel.inviteClientAsMember(target);
    target.queueOutput(":" + client.getNickname() + "!" + client.getUsername() + "@" + client.getIP() + " INVITE " + target.getNickname() + " :" + channel.getName() + "\r\n");
	throw CliExc(RPL_INVITING, target.getNickname() + " " + channel.getName(), "");
}

/* ------------------------------------------------------------------------ */

/* ----------------------            MODE            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *
 */
		ModeCommand::ModeCommand(const Message &message)
			: ACommand(message) {}

/**
 *	Could be improved:
 * 		- Code modularization
 */
void	ModeCommand::execute(Server &data, Socket &client) {

    if (_args.empty())
        throw CliExc(RPL_NEEDMOREPARAMS, "MODE", "(usage) MODE <channel> <modes> [parameters]");

    Channel &channel = data.findChannel(_args[0]);

	if (_args.size() == 1) {

		std::string modes = "+";
		std::string parameters;

		if (channel.isInviteOnly())
			modes += "i";

		if (channel.isTopicRestricted())
			modes += "t";

		if (!channel.getKey().empty()) {
			modes += "k";
			parameters += " *";
		}
	 
		if (channel.getLimit() > 0) {
			modes += "l";

		std::ostringstream limit;
		limit << channel.getLimit();

		parameters += " " + limit.str();
		}

        throw CliExc(RPL_CHANNELMODEIS, _args[0] + " " + modes + parameters, "");
    }

    if (!channel.isClientMember(client))
		throw CliExc(RPL_NOTONCHANNEL, _args[0], "");

    if (!channel.isClientOperator(client))
		throw CliExc(RPL_CHANOPRIVSNEEDED, _args[0], "");

    const std::string &modeString = _args[1];

    if (modeString.empty() || (modeString[0] != '+' && modeString[0] != '-'))
        return;

    bool adding = true;

    std::string appliedModes;
    std::string appliedParams;

    std::string currentPrefix = "MODE " + _args[0] + " ";

    std::string finalModes;

    size_t paramIndex = 2;

    for (size_t i = 0; i < modeString.size(); ++i) {

        char mode = modeString[i];

        if (mode == '+') {
            adding = true;
            continue;
        }

        if (mode == '-') {
            adding = false;
            continue;
        }

        bool changed = false;

        if (mode == 'i') {

            if (channel.isInviteOnly() != adding) {

                channel.setInviteOnly(adding);
                changed = true;
            }
        }
        else if (mode == 't') {

            if (channel.isTopicRestricted() != adding) {

                channel.setTopicRestricted(adding);
                changed = true;
            }
        }
        else if (mode == 'k') {

            if (adding) {

                if (paramIndex >= _args.size())
                    throw CliExc(RPL_NEEDMOREPARAMS, "MODE", "(usage) MODE <channel> +k <key>");

                const std::string &key = _args[paramIndex++];

                if (channel.getKey() != key) {

                    channel.setKey(key);
                    changed = true;

                    appliedParams += " " + key;
                }
            }
            else {

                if (!channel.getKey().empty()) {
                    channel.setKey("");
					changed = true;
                }

                if (paramIndex < _args.size())
                    ++paramIndex;
            }
        }
        else if (mode == 'o') {

            if (paramIndex >= _args.size())
				throw CliExc(RPL_NEEDMOREPARAMS, "MODE", "(usage) MODE <channel> +/-o <nickname>");

            const std::string &nickname = _args[paramIndex++];

            Socket &target = data.findClient(nickname);

            if (!channel.isClientMember(target)) {
                client.queueOutput(client.newReply(RPL_USERNOTINCHANNEL, nickname + " " + _args[0], ""));
                continue;
            }

            if (adding) {
                if (!channel.isClientOperator(target)) {

                    channel.addClientAsOperator(target);
                    changed = true;
                }
            }
            else {

                if (channel.isClientOperator(target)) {

                    channel.removeClientAsOperator(target);
                    changed = true;
                }
            }

            if (changed)
                appliedParams += " " + nickname;
        }

        else if (mode == 'l') {

            if (adding) {

                if (paramIndex >= _args.size())
                    throw CliExc(RPL_NEEDMOREPARAMS, "MODE", "(usage) MODE <channel> +l <limit>");

                const std::string &value = _args[paramIndex++];

                char *end = NULL;

                long limit = std::strtol(value.c_str(), &end, 10);

                if (end == value.c_str() || *end != '\0' || limit <= 0 || limit > INT_MAX)
                    continue;

                if (static_cast<long>(channel.getLimit()) != limit) {
                    channel.setLimit(static_cast<int>(limit));
                    changed = true;
                    appliedParams += " " + value;
                }
            }
            else {

                if (channel.getLimit() > 0) {
					channel.setLimit(0);
                    changed = true;
                }
            }
        }

        else {

			std::string			str(1, mode);

            client.queueOutput(client.newReply(RPL_UNKNOWNMODE, str, "is unknown mode char to me"));
            continue;
        }

        if (changed) {

            if (finalModes.empty() || finalModes[finalModes.size() - 1] != (adding ? '+' : '-')) {

                finalModes += adding ? "+" : "-";
            }

            finalModes += mode;
        }
    }

    if (finalModes.empty())
        return;

    std::string reply = currentPrefix + finalModes;

    if (!appliedParams.empty())
        reply += appliedParams;

    channel.broadcast(client, reply, true);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            END             ---------------------- */

/* ------------------------------------------------------------------------ */