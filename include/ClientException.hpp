#ifndef CLIENTEXCEPTION_HPP
# define CLIENTEXCEPTION_HPP

# include "IRCException.hpp"
# include "Replies.hpp"

# include <string>
# include <map>

class Socket;

/**
 * 
 */
class ClientException : virtual public IRCException {

	private:

		replyco			_code;

	public:

								ClientException(const std::string &message);
								ClientException(const replyco code, const std::string &message);
		virtual					~ClientException() throw();
		
		const std::string 		format(Socket &client, const std::string &sufix) const;
		replyco					getCode() const;
};

typedef ClientException	CliExc;

#endif