#ifndef ACOMMAND_HPP
# define ACOMMAND_HPP

# include "ICommand.hpp"
# include "Server.hpp"

# include <sstream>
# include <iomanip>

class ACommand : public ICommand {

    protected:

        static std::string  prefix(const Socket &client);

    public:

        virtual ~ACommand() {}

};

class PassCommand : public ACommand {

    public:

        void    execute(const Message &msg, Server &server, Socket &client);

};

class UserCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &, Socket &client);

};

class NickCommand : public ACommand {
    
    private:

        bool    isValidNick(const std::string &nick);
        void    saveNickname(const std::string &nick, Server &server, Socket &client);

    public:

        void    execute(const Message &msg, Server &server, Socket &client);

};

class CapCommand : public ACommand {


    private:

        void    ls(Socket &client, const std::string &target);
        void    list(Socket &client, const std::string &target);
        void    req(Socket &client, const std::string &target);
        void    end(Socket &client);

    public:

        void    execute(const Message &msg, Server &, Socket &client);

};

class JoinCommand : public ACommand {

    private:

        void    addClientAsMember(Channel &channel, Socket &client);
        void    verifyChannelLimit(Channel &channel, Socket &client);
        void    verifyChannelInviteOnly(Channel &channel, Socket &client);
        void    verifyChannelKey(std::string &key, Channel &channel, Socket &client);
        void    joinChannel(std::string &channelName, Server &server, Socket &client);
        void    joinChannel(std::string &channelName, std::string &channelKey, Server &server, Socket &client);

    public:

        void    execute(const Message &msg, Server &server, Socket &client);

};

class PrivmsgCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

class QuitCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

class TopicCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

class ModeCommand : public ACommand {

    public:
    
        void execute(const Message &msg, Server &server, Socket &client);

};

class KickCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

class InviteCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

class PartCommand : public ACommand {

    public:

        void execute(const Message &msg, Server &server, Socket &client);

};

#endif
