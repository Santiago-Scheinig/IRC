#include "Socket.hpp"

/**
 * 
 */
static const Socket::prefix prefixArr[] = {
    
	// CONNECTION REGISTRATION
    {RPL_WELCOME,            "Welcome to the Internet Relay Network "},
    {RPL_YOURHOST,           "Your host is "},
    {RPL_CREATED,            "This server was created "},
    {RPL_MYINFO,             ""},

    // SERVER INFORMATION
    {RPL_LUSERCLIENT,        "There are "},
    {RPL_LUSEROP,            ""},
    {RPL_LUSERUNKNOWN,       ""},
    {RPL_LUSERCHANNELS,      ""},
    {RPL_LUSERME,            "I have "},

    // CHANNEL INFORMATION
    {RPL_NOTOPIC,            "No topic is set "},
    {RPL_TOPIC,              ""},
    {RPL_NAMREPLY,           ""},
    {RPL_ENDOFNAMES,         "End of /NAMES list "},

    // GENERAL ERRORS
    {RPL_NOSUCHNICK,         "No such nick/channel "},
    {RPL_NOSUCHSERVER,       "No such server "},
    {RPL_NOSUCHCHANNEL,      "No such channel "},
    {RPL_CANNOTSENDTOCHAN,   "Cannot send to channel "},
    {RPL_TOOMANYCHANNELS,    "You have joined too many channels "},
    {RPL_NOORIGIN,           "No origin specified "},
	{RPL_INVALIDCAP, 		 "Invalid CAP command "},
    {RPL_NORECIPIENT,        "No recipient given "},
    {RPL_NOTEXTTOSEND,       "No text to send "},
	{RPL_INPUTTOOLONG,		 "Input too long "},
    {RPL_UNKNOWNCOMMAND,     "Unknown command "},

    // NICKNAME ERRORS
    {RPL_NONICKNAMEGIVEN,    "No nickname given "},
    {RPL_ERRONEUSNICKNAME,   "Erroneous nickname "},
    {RPL_NICKNAMEINUSE,      "Nickname is already in use "},

    // CHANNEL ERRORS
    {RPL_USERNOTINCHANNEL,   "They aren't on that channel "},
    {RPL_NOTONCHANNEL,       "You're not on that channel "},
    {RPL_USERONCHANNEL,      "is already on channel "},
    {RPL_CHANNELISFULL,      "Cannot join channel (+l) "},
	{RPL_UNKNOWNMODE,		 ""},
    {RPL_INVITEONLYCHAN,     "Cannot join channel (+i) "},
    {RPL_BANNEDFROMCHAN,     "Cannot join channel (+b) "},
    {RPL_BADCHANNELKEY,      "Cannot join channel (+k) "},
    {RPL_CHANOPRIVSNEEDED,   "You're not channel operator "},

    // REGISTRATION ERRORS
    {RPL_NOTREGISTERED,      "You have not registered "},
    {RPL_NEEDMOREPARAMS,     "Not enough parameters "},
    {RPL_ALREADYREGISTERED,  "You may not reregister "},
    {RPL_PASSMISMATCH,    	 "Password incorrect "},

    {RPL_END, ""}
};

/* ------------------------------------------------------------------------ */

/* ---------------------------   CONSTRUCTORS   --------------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
						Socket::Socket(int fd, const std::string &ip)	
							:	_ip(ip),
								_hasPass(false),
								_registered(false),
								_closing(false) {
	_pollFD.fd = fd;
	_pollFD.events = POLLIN;
	_pollFD.revents = 0;
}

/**
 * 
 */
						Socket::~Socket() {}


/* ------------------------------------------------------------------------ */

/* --------------------------- MEMBER FUNCTIONS --------------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
bool					Socket::dataRead() {
	char	buf[512];

	ssize_t n = recv(_pollFD.fd, buf, sizeof(buf), 0);

	if (n == 0)
		return (false);

	if (n < 0) {

		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
			return (true);

		return (false);
	}

	_buffIn.append(buf, n);

	return (true);
}

/**
 * 
 */
bool					Socket::nextLine(std::string &line) {
	std::string::size_type	pos = _buffIn.find('\n');

	if (pos == std::string::npos) {

		if (_buffIn.size() > 512) {

			_buffIn.clear();
			queueOutput(newReply(RPL_INPUTTOOLONG, "", ""));
		}
		
		return (false);
	
	}

	line = _buffIn.substr(0, pos);
	_buffIn.erase(0, pos + 1);
	
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);
	
	return (true);
}

/**
 * 
 */
void					Socket::queueOutput(const std::string &msg) {
	_buffOut += msg;
	_pollFD.events |= POLLOUT;
}

/**
 * 
 */
bool					Socket::dataSend() {
	
	if (!_buffOut.empty()) {
		ssize_t n = send(_pollFD.fd, _buffOut.data(), _buffOut.size(), MSG_NOSIGNAL);
		
		if (n == 0)
			return (false);
		
		if (n < 0) {
			
			if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
				return (true);
			
			return (false);
		}

		_buffOut.erase(0, n);
	}

	if (_buffOut.empty())
		_pollFD.events &= ~POLLOUT;
	
	return (true);
}

/**
 *	
 */
std::string 			Socket::newReply(const replyco code, const std::string &params, const std::string &text) {
	std::ostringstream  reply;
	std::string         trailing;
	std::string			target = "*";
	int					i = 0;

	if (code == RPL_ERROR)
		return ("ERROR :" + text + "\r\n");
	if (code == RPL_NON_NUMERIC)
		return (":" SERVER_NAME " " + text + "\r\n");

	while (prefixArr[i].code != RPL_END && prefixArr[i].code != code)
		i++;

	trailing = prefixArr[i].str + text;
	trailing.erase(trailing.find_last_not_of(' ') + 1);

	if (!_nickname.empty())
		target = _nickname;

	reply << ":" << SERVER_NAME << " " << std::setw(3) << std::setfill('0')
		  << static_cast<int>(code) << " " << target;
	if (!params.empty())
		reply << " " << params;
	if (!trailing.empty())
		reply << " :" << trailing;
	reply << "\r\n";
	return (reply.str());
}

/* ------------------------------------------------------------------------ */

/* ---------------------------      SETTERS     --------------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
void					Socket::setNickname(const std::string &str) {
	_nickname = str;
}

/**
 * 
 */
void					Socket::setUsername(const std::string &str) {
	_username = str;
}

/**
 * 
 */
void					Socket::setRealname(const std::string &str) {
	_realname = str;
}

/**
 * 
 */
void					Socket::setRegistered(bool ans) {
	_registered = ans;
}

/**
 * 
 */
void					Socket::setPass(bool ans) {
	_hasPass = ans;
}

/**
 * 
 */
void					Socket::setClosing() {
	_closing = true;
	_pollFD.events &= ~POLLIN;
}

/* ------------------------------------------------------------------------ */

/* ---------------------------      GETTERS     --------------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
const std::string		&Socket::getNickname() const throw() {
	return (_nickname);
}

/**
 * 
 */
const std::string		&Socket::getUsername() const throw() {
	return (_username);
}

/**
 * 
 */
const std::string		&Socket::getRealname() const throw() {
	return (_realname);
}

/**
 * 
 */
const struct pollfd		&Socket::getPollFD() const throw() {
	return (_pollFD);
}

/**
 * 
 */
const int				&Socket::getFD() const throw() {
	return (_pollFD.fd);
}

/**
 * 
 */
const std::string		&Socket::getIP() const throw() {
	return (_ip);
}

/**
 * 
 */
bool					Socket::hasPendingOutput() const throw() {
	return !(_buffOut.empty());
}

/**
 * 
 */
bool					Socket::hasPass() const throw() {
	return (_hasPass);
}

/**
 * 
 */
bool					Socket::isRegistered() const throw() {
	return (_registered);
}

/**
 * 
 */
bool					Socket::isClosing() const throw() {
	return (_closing);
}

/* ------------------------------------------------------------------------ */

/* ---------------------------        END       --------------------------- */

/* ------------------------------------------------------------------------ */
