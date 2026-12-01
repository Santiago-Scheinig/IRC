#ifndef CHANNEL_HPP
# define CHANNEL_HPP

# include "Socket.hpp"

# include <map> 
# include <set>
# include <string>

# include <cstddef>

/**
 * 
 */
class Channel {

	private:

		std::string 			    _name; 
		std::string 				_key;
		std::string 				_topic;
		size_t 						_limit;
		bool 						_inviteOnly;
		bool 						_topicRestricted;

		std::map<Socket *, bool>    _members;
		std::set<Socket *> 			_invited;

	public:
									Channel(const std::string &name);
									~Channel();

		const std::string 			&getKey() const;
		const std::string 			&getName() const;
		const std::string 			&getTopic() const;
		const size_t 				&getLimit() const;
		size_t		 				getMemberCount() const;
		std::string 				getMemberList() const;
		
		bool 						isInviteOnly() const;
		bool 						isTopicRestricted() const;
		bool 						isClientInvited(const Socket &client) const;
		bool 						isClientOperator(const Socket &client) const;
		bool 						isClientMember(const Socket &client) const;
		bool 						empty() const;

        void 						setKey(const std::string &key);
        void 						setLimit(size_t limit);
		void 						setInviteOnly(bool enabled);
		void						setTopicRestricted(bool enabled);
		void 						setTopic(const std::string &topic);

		void						collectMembers(std::set<Socket *> &out) const;
		void 						addClientAsMember(Socket &client, bool isOperator);
		void 						addClientAsOperator(Socket &client);
		void 						inviteClientAsMember(Socket &client);
		void 						removeClientAsMember(Socket &client);
        void 						removeClientAsOperator(Socket &client);

		void 						broadcast(const Socket &client, const std::string &reply, bool includeClient);
};

#endif
