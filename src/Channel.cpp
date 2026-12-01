#include "Channel.hpp"

/* ------------------------------------------------------------------------ */

/* ----------------------        CONSTRUCTORS        ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *
 */
                    Channel::Channel(const std::string &name) 
                        :   _name(name),
                            _key(""), 
                            _topic(""),
                            _limit(0), 
                            _inviteOnly(false),
							_topicRestricted(false) {}

/**
 *
 */
                    Channel::~Channel() {}

/* ------------------------------------------------------------------------ */

/* ----------------------      MEMBER MANAGMENT      ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
void				Channel::collectMembers(std::set<Socket *> &out) const {
	for (std::map<Socket *, bool>::const_iterator it = _members.begin(); it != _members.end(); ++it)
		out.insert(it->first);
}

/**
 * 
 */
std::string 		Channel::getMemberList() const {
	std::string	list;

	for (std::map<Socket *, bool>::const_iterator it = _members.begin(); it != _members.end(); ++it) {
		if (!list.empty())
			list += " ";
		if (it->second)
			list += "@";
		list += it->first->getNickname();
	}
	return (list);
}

/**
 *
 */
void                Channel::addClientAsMember(Socket &client, bool isOperator) {

    if (isInviteOnly())
        _invited.erase(&client);
    _members.insert(std::make_pair(&client, isOperator));
}

/**
 *
 */
void                Channel::removeClientAsMember(Socket &client) {
    if (isInviteOnly())
        _invited.erase(&client);
    _members.erase(&client);
}

/**
 *
 */
void                Channel::inviteClientAsMember(Socket &client) {
    if (isInviteOnly())
        _invited.insert(&client);
}

/**
 * 
 */
void				Channel::broadcast(const Socket &client, const std::string &reply, bool includeClient) {
	std::string	prefix = (":" + client.getNickname() + "!" + client.getUsername() + "@" + client.getIP());

	for (std::map<Socket *, bool>::iterator it = _members.begin(); it != _members.end(); ++it) {
		if (it->first->getNickname() == client.getNickname() && !includeClient)
			continue;
		it->first->queueOutput(prefix + " " + reply + "\r\n");
	}
}

/* ------------------------------------------------------------------------ */

/* ----------------------     OPERATOR MANAGMENT     ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *
 */
void                Channel::addClientAsOperator(Socket &client) {
    std::map<Socket *, bool>::iterator  it = _members.find(&client);
    
    if (it == _members.end())
        return;
    
    it->second = true;
}

/**
 *
 */
void                Channel::removeClientAsOperator(Socket &client) {
    std::map<Socket *, bool>::iterator  it = _members.find(&client);
    
    if (it != _members.end())
        it->second = false;
}

/* ------------------------------------------------------------------------ */

/* ----------------------          GETTERS           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 *
 */
const std::string   &Channel::getName() const {
    return (_name);
}

/**
 *
 */
const std::string   &Channel::getTopic() const {
    return (_topic);
}

/**
 *
 */
const std::string   &Channel::getKey() const {
    return (_key);
}

/**
 *
 */
const size_t        &Channel::getLimit() const {
    return (_limit);
}

/**
 *
 */
size_t       		Channel::getMemberCount() const {
    return (_members.size());
}

/**
 *
 */
bool                Channel::isInviteOnly() const {
    return (_inviteOnly);
}

/**
 *
 */
bool                Channel::isClientOperator(const Socket &client) const {
    std::map<Socket *, bool>::const_iterator    it = _members.find(const_cast<Socket *>(&client));
    
    if (it == _members.end())
        return (false);
    
    return (it->second);
}

/**
 * 
 */
bool 				Channel::isTopicRestricted() const {
	return (_topicRestricted);
}

/**
 *
 */
bool                Channel::isClientInvited(const Socket &client) const {
    return (_invited.find(const_cast<Socket *>(&client)) != _invited.end());
}

/**
 *
 */
bool                Channel::isClientMember(const Socket &client) const {
    return (_members.find(const_cast<Socket *>(&client)) != _members.end());
}

/**
 *
 */
bool                Channel::empty() const {
    return (_members.empty());
}

/* ------------------------------------------------------------------------ */

/* ----------------------          SETTERS           ---------------------- */

/* ------------------------------------------------------------------------ */

/**
 * 
 */
void				Channel::setTopicRestricted(bool enabled) {
	_topicRestricted = enabled;
}

/**
 *
 */
void                Channel::setTopic(const std::string &topic) {
    _topic = topic;
}

/**
 *
 */
void                Channel::setInviteOnly(bool enabled) {
    _inviteOnly = enabled;
}

/**
 *
 */
void                Channel::setKey(const std::string &key) {
    _key = key;
}

/**
 *
 */
void                Channel::setLimit(size_t limit) {
    _limit = limit;
}

/* ------------------------------------------------------------------------ */

/* ----------------------             END            ---------------------- */

/* ------------------------------------------------------------------------ */