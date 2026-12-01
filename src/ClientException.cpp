#include "ClientException.hpp"
#include "Socket.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------        CONSTRUCTORS        ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
					CliExc::ClientException(const std::string &message)
							:	IRCException(message),
								_code(RPL_END),
								_params() {}

/**
 * 
 */
					CliExc::ClientException(const replyco code, const std::string &message)
							:	IRCException(message),
								_code(code),
								_params() {}

/**
 * 
 */								
					CliExc::ClientException(const replyco code, const std::string &params, const std::string &message)
							:	IRCException(message),
								_code(code),
								_params(params) {}

/**
 * 
 */
					CliExc::~ClientException() throw() {}

/**
 * 
 */					
const std::string	CliExc::format(Socket &client, const std::string &sufix) const {
	return (INFO "[" + client.getNickname() + "] " + sufix + EOM);
}

/**
 * 
 */
const std::string	&CliExc::getParams() const {
	return (_params);
}

/**
 * 
 */
replyco				CliExc::getCode() const {
	return (_code);
}

/* ------------------------------------------------------------------------ */

/* ----------------------            END             ---------------------- */

/* ------------------------------------------------------------------------ */