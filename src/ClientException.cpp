#include "ClientException.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------        CONSTRUCTORS        ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
					CliExc::ClientException(const std::string &message)
							:	IRCException(message),
								_code(END) {}

					CliExc::ClientException(const Socket::replyco code, const std::string &message)
							:	IRCException(message),
								_code(code) {}

/**
 * 
 */
					CliExc::~ClientException() throw() {}

/**
 * 
 */
const std::string	CliExc::format(Socket &client, const std::string &sufix) const {
	return (INFO + "[" + client.getNickname() + "] " + sufix + EOM);
}

Socket::replyco		CliExc::getCode() const {
	return (_code);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            END             ---------------------- */

/* ------------------------------------------------------------------------ */