#include "ACommand.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------          PRIVMSG           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void PrivmsgCommand::execute(Server &data, Socket &client) {

    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.empty()) {
        client.queueOutput(client.newReply(RPL_NORECIPIENT, "(usage) PRIVMSG <target> [:message]"));
        return;
    }

    if (!msg.hasTrailing() || msg.getTrailing().empty()) {
        client.queueOutput(client.newReply(RPL_NOTEXTTOSEND, "(usage) PRIVMSG <target> [:message]"));
        return;
    }

    std::vector<std::string> targets = ACommand::split(p[0], ',');

    for (std::vector<std::string>::iterator it = targets.begin();
            it != targets.end(); ++it) {

        std::string reply = prefix(client) + " PRIVMSG " + *it + " :" + msg.getTrailing() + "\r\n";

        if ((*it)[0] == '#' || (*it)[0] == '&') {
            Channel &channel = data.findChannel(*it);

            if (!channel.isClientMember(client)) {
                client.queueOutput(client.newReply(RPL_CANNOTSENDTOCHAN, "client is not a member"));
                continue;
            }

            channel.broadcast(reply, client);
        }
        else {
            Socket &target = data.findClient(*it);

            target.queueOutput(reply);
        }
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------            QUIT            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; Reply must be created using client.newReply() for non numeric replies
 */
void QuitCommand::execute(const Message &msg, Server &server, Socket &client) {
    std::string reason = "Client Quit";
    std::string reply = prefix(client) + " QUIT :" + reason + "\r\n";

    if (msg.hasTrailing())
        reason = msg.getTrailing();

    server.removeClientFromChannels(client);
    client.queueOutput(reply);
    client.setClosing();
    //throw CliExc::CliExc();
}

/* ------------------------------------------------------------------------ */

/* ----------------------           TOPIC            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void TopicCommand::execute(const Message &msg, Server &server, Socket &client) {
    
    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.empty()) {
        client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) TOPIC <channel> [:topic]"));
        //throw CliExc::CliExc();
    }

    Channel &channel = server.findChannel(p[0]);

    if (!channel.isClientMember(client)) {
        client.queueOutput(client.newReply(Socket::ERR_NOTONCHANNEL, p[0]));
        //throw CliExc::CliExc();
    }

    if (!msg.hasTrailing()) {
        if (channel.getTopic().empty())
            client.queueOutput(client.newReply(Socket::RPL_NOTOPIC, ""));
        else
            client.queueOutput(client.newReply(Socket::RPL_TOPIC, channel.getTopic()));
    }

    if (!channel.isClientOperator(client)) {
        client.queueOutput(client.newReply(Socket::ERR_CHANOPRIVSNEEDED, p[0]));
        //throw CliExc::CliExc();
    }

    channel.setTopic(msg.getTrailing());

    std::string reply = prefix(client) + " TOPIC " + p[0] + " :" + msg.getTrailing() + "\r\n";

    channel.broadcast(reply, client);
    client.queueOutput(reply);
    //throw CliExc::CliExc();
}

/* ------------------------------------------------------------------------ */

/* ----------------------            MODE            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void ModeCommand::execute(const Message &msg, Server &server, Socket &client) {
    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.empty()) {
        client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) MODE <channel> <modes> [parameters]"));
        return;
    }

    Channel &channel = server.findChannel(p[0]);

    if (p.size() == 1) {

        std::string parameters;

        if (!channel.getKey().empty())
            parameters += " " + channel.getKey();

        if (channel.getLimit() > 0) {
            std::ostringstream limit;
            limit << channel.getLimit();
            parameters += " " + limit.str();
        }

        client.queueOutput(client.newReply(Socket::RPL_CHANNELMODEIS, p[0] + " " + parameters));
        return;
    }

    if (!channel.isClientMember(client)) {
        client.queueOutput(client.newReply(Socket::ERR_NOTONCHANNEL, p[0]));
        return;
    }

    if (!channel.isClientOperator(client)) {
        client.queueOutput(client.newReply(Socket::ERR_CHANOPRIVSNEEDED, p[0]));
        return;
    }

    const std::string &modeString = p[1];

    if (modeString.empty() || (modeString[0] != '+' && modeString[0] != '-'))
        return;

    bool adding = true;

    std::string appliedModes;
    std::string appliedParams;

    std::string replyPrefix = prefix(client);

    std::string currentPrefix = replyPrefix + " MODE " + p[0] + " ";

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

                if (paramIndex >= p.size()) {
                    client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) MODE <channel> +k <key>"));
                    return;
                }

                const std::string &key = p[paramIndex++];

                if (channel.getKey() != key) {

                    channel.setKey(key);
                    changed = true;

                    appliedParams += " " + key;
                }
            }
            else {

                if (!channel.getKey().empty()) {
                    changed = true;
                }

                if (paramIndex < p.size())
                    ++paramIndex;
            }
        }
        else if (mode == 'o') {

            if (paramIndex >= p.size()) {

                client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) MODE <channel> +/-o <nickname>"));
                return;
            }

            const std::string &nickname = p[paramIndex++];

            Socket &target = server.findClient(nickname);

            if (!channel.isClientMember(target)) {
                client.queueOutput(client.newReply(Socket::ERR_USERNOTINCHANNEL, nickname));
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

                if (paramIndex >= p.size()) {

                    client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) MODE <channel> +l <limit>"));
                    return;
                }

                const std::string &value = p[paramIndex++];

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
                    changed = true;
                }
            }
        }

        else {

            std::ostringstream error;

            error << mode;

            client.queueOutput(client.newReply(Socket::ERR_UNKNOWNMODE, mode + "is unknown mode char to me"));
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

    reply += "\r\n";

    channel.broadcast(reply, client);
    client.queueOutput(reply);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            KICK            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void KickCommand::execute(const Message &msg, Server &server, Socket &client) {

    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.size() < 2) {
        client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) MODE <channel> <nickname> [:reason]"));
        return;
    }

    Channel &channel = server.findChannel(p[0]);

    if (!channel.isClientMember(client)) {
        client.queueOutput(client.newReply(Socket::ERR_NOTONCHANNEL, p[0]));
        return;
    }

    if (!channel.isClientOperator(client)) {
        client.queueOutput(client.newReply(Socket::ERR_CHANOPRIVSNEEDED, p[0]));
        return;
    }

    Socket &target = server.findClient(p[1]);

    if (!channel.isClientMember(target)) {
        client.queueOutput(client.newReply(Socket::ERR_USERNOTINCHANNEL, target.getNickname()));
        return;
    }

    std::string reason = client.getNickname();
    
    if (msg.hasTrailing())
        reason = msg.getTrailing();

    std::string reply = prefix(client) + " KICK " + p[0] + " " + p[1] + " :" + reason + "\r\n";

    channel.broadcast(reply, client);
    client.queueOutput(reply);
    channel.removeClientAsMember(target);

    /**
     * This is a tricky delete;
     */
    if (channel.empty()) {
        server.deleteChannel();
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------           INVITE           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void InviteCommand::execute(const Message &msg, Server &server, Socket &client) {
        
    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.size() < 2) {
        client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) INVITE <nickname> <channel>"));
        return;
    }

    Socket  &target = server.findClient(p[0]);
    Channel &channel = server.findChannel(p[1]);

    if (!channel.isClientMember(client)) {
        client.queueOutput(client.newReply(Socket::ERR_NOTONCHANNEL, channel.getName()));
        return;
    }

    if (channel.isClientMember(target)) {
        client.queueOutput(client.newReply(Socket::ERR_USERONCHANNEL, p[0]));
        return;
    }

    std::string reply = prefix(client) + " INVITE " + p[0] + " :" + p[1] + "\r\n";

    target.queueOutput(reply);
}

/* ------------------------------------------------------------------------ */

/* ----------------------          DISPATCH          ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 */
void CommandRegistry::exe(const Message &msg, Server &server, Socket &client) {
    const std::string &cmd = msg.getCommand();

    if (cmd == "CAP") {
        CapCommand command = ACommand(msg);
        command.execute(server, client);
    }
    else if (cmd == "PASS") {
        PassCommand command;
        command.execute(msg, server, client);
    }
    else if (cmd == "NICK") {
        NickCommand command;
        command.execute(msg, server, client);
    }
    else if (cmd == "USER") {
        UserCommand command;
        command.execute(msg, server, client);
    }
    else {
        if (!client.hasPass()) {
            client.queueOutput(client.newReply(Socket::ERR_PASSMISMATCH, "You need to instert the server password to proceed. (usage) PASS <password>"));
            return;
        }
        if (cmd == "JOIN") {
            JoinCommand command;
            command.execute(msg, server, client);
        }
        // else if (cmd == "PART") {
        //     PartCommand command;
        //     command.execute(msg, server, client);
        // }
        // else if (cmd == "WHO") {
        //     WhoCommand command;
        //     command.execute(msg, server, client);
        // }
        else if (cmd == "PRIVMSG") {
            PrivmsgCommand command;
            command.execute(msg, server, client);
        }
        else if (cmd == "QUIT") {
            QuitCommand command;
            command.execute(msg, server, client);
        }
        else if (cmd == "TOPIC") {
            TopicCommand command;
            command.execute(msg, server, client);
        }
        else if (cmd == "MODE") {
            ModeCommand command;
            command.execute(msg, server, client);
        }
        else if (cmd == "KICK") {
            KickCommand command;
            command.execute(msg, server, client);
        }
        else if (cmd == "INVITE") {
            InviteCommand command;
            command.execute(msg, server, client);
        }
        else {
            client.queueOutput(client.newReply(Socket::ERR_UNKNOWNCOMMAND, cmd));
        }
    }
}


/* ------------------------------------------------------------------------ */

/* ----------------------          UTILITY           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Does something like this already exist?
 */
std::vector<std::string>    CommandRegistry::split(const std::string &str, char sep) {
    std::vector<std::string>    result;
    std::stringstream           ss(str);
    std::string                 item;

    while (std::getline(ss, item, sep))
        if (!item.empty())
            result.push_back(item);

    return (result);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            PART            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 * Could be implemented:
 */
void PartCommand::execute(const Message &msg, Server &server, Socket &client) {
    
    if (!client.isRegistered())
        return;

    const std::vector<std::string> &p = msg.getParams();

    if (p.empty()) {
        client.queueOutput(client.newReply(Socket::ERR_NEEDMOREPARAMS, "(usage) PART <channel> [:reason]"));
        return;
    }

    std::vector<std::string> channels = CommandRegistry::split(p[0], ',');

    for (std::vector<std::string>::iterator it = channels.begin();
            it != channels.end(); ++it) {

        Channel &channel = server.findChannel(*it);

        if (!channel.isClientMember(client)) {
            client.queueOutput(client.newReply(Socket::ERR_NOTONCHANNEL, channel.getName()));
            continue;
        }

        std::string reply = prefix(client) + " PART " + *it;

        if (msg.hasTrailing())
            reply += " :" + msg.getTrailing();

        reply += "\r\n";

        channel.broadcast(reply, client);
        client.queueOutput(reply);
        channel.removeClientAsMember(client);

        /**
         * This is a tricky problem
         */
        if (channel.empty())
            server.deleteChannel();
    }
}

/* ------------------------------------------------------------------------ */

/* ----------------------             WHO            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Could be implemented;
 */
//void    WhoCommand::execute(const Message &msg, Server &server, Socket &client);