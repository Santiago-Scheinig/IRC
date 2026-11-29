#ifndef REPLIES_HPP
# define REPLIES_HPP

enum 	 			replyco {

			RPL_ERROR 				= -1,
    		RPL_END 				= 000,
			RPL_NON_NUMERIC			= 600,

		    /* CONNECTION REGISTRATION */

   			RPL_WELCOME             = 001,
   			RPL_YOURHOST            = 002,
   			RPL_CREATED             = 003,
   			RPL_MYINFO              = 004,

    		/* SERVER INFORMATION */

    		RPL_LUSERCLIENT         = 251,
    		RPL_LUSEROP             = 252,
    		RPL_LUSERUNKNOWN        = 253, 
    		RPL_LUSERCHANNELS       = 254,
    		RPL_LUSERME             = 255,

    		/* CHANNEL INFORMATION */

			RPL_CHANNELMODEIS		= 324,
    		RPL_NOTOPIC             = 331,
    		RPL_TOPIC               = 332,
			RPL_INVITING			= 341,
    		RPL_NAMREPLY            = 353,
    		RPL_ENDOFNAMES          = 366,

    		/* GENERAL ERRORS */

    		RPL_NOSUCHNICK          = 401,
    		RPL_NOSUCHSERVER        = 402, 
    		RPL_NOSUCHCHANNEL       = 403,
    		RPL_CANNOTSENDTOCHAN    = 404,
    		RPL_TOOMANYCHANNELS     = 405,

    		RPL_NOORIGIN            = 409,
			RPL_INVALIDCAP			= 410,
    		RPL_NORECIPIENT         = 411,
    		RPL_NOTEXTTOSEND        = 412,
			RPL_INPUTTOOLONG		= 417,
    		RPL_UNKNOWNCOMMAND      = 421,

    		/* NICKNAME ERRORS */

    		RPL_NONICKNAMEGIVEN     = 431,
    		RPL_ERRONEUSNICKNAME    = 432,
    		RPL_NICKNAMEINUSE       = 433,

    		/* CHANNEL ERRORS */

    		RPL_USERNOTINCHANNEL    = 441,
    		RPL_NOTONCHANNEL        = 442,
    		RPL_USERONCHANNEL       = 443,

    		RPL_CHANNELISFULL       = 471,
			RPL_UNKNOWNMODE			= 472,
    		RPL_INVITEONLYCHAN      = 473,
    		RPL_BANNEDFROMCHAN      = 474,
    		RPL_BADCHANNELKEY       = 475,
    		RPL_CHANOPRIVSNEEDED    = 482,

    		/* REGISTRATION ERRORS */

    		RPL_NOTREGISTERED       = 451,
    		RPL_NEEDMOREPARAMS      = 461,
    		RPL_ALREADYREGISTERED   = 462,
    		RPL_PASSMISMATCH      	= 464

		};

#endif