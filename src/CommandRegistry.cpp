#include "ACommand.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------            PART            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Must be improved: CliExc as Log; return; / Reply as ACommand:: instead of Socket / Code modularization
 * Could be implemented:
 */
/* void PartCommand::execute(const Message &msg, Server &server, Socket &client) {
    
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

        if (channel.empty())
            server.deleteChannel();
    }
}
 */
/* ------------------------------------------------------------------------ */

/* ----------------------             WHO            ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * Could be implemented;
 */
//void    WhoCommand::execute(const Message &msg, Server &server, Socket &client);