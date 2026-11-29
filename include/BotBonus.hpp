#ifndef BOTBONUS_HPP
# define BOTBONUS_HPP
 
# include <iostream>
# include <sstream>
# include <string>
# include <vector>
# include <cstdlib>
# include <cstring>
# include <cerrno>
# include <cctype>
# include <csignal>
# include <unistd.h>
# include <sys/types.h>
# include <sys/socket.h>
# include <sys/select.h>
# include <sys/time.h>
# include <netinet/in.h>
# include <arpa/inet.h>
 
# define IRC_MAX_LINE            512
# define IRC_BUFFER_SIZE         4096
# define IRC_MAX_STRESS_CLIENTS  20
 
class IrcBot
{
    public:
        IrcBot(const std::string &host,
               int port,
               const std::string &password,
               const std::string &channel);
        ~IrcBot();
 
        bool startBot();
        bool startStress(int amount);
        bool startTests(bool verbose);
        void stop();
 
    private:
        enum Mode { BOT, STRESS, TEST };
 
        struct Client
        {
            int         fd;
            int         id;
            bool        connected;
            bool        registered;
            bool        capNegotiating;
            bool        joined;
            std::string nickname;
            std::string username;
            std::string inputBuffer;
 
            Client();
        };
 
        struct TestEnv;
 
        IrcBot(const IrcBot &);
        IrcBot &operator=(const IrcBot &);
 
        /* logging */
        void log(const std::string &type, const std::string &message) const;
        void trace(const std::string &type, const std::string &message) const;
 
        /* connection */
        int  createConnection();
        bool connectClient(Client &client);
        void disconnectClient(Client &client);
        bool sendBytes(Client &client, const std::string &data);
        bool sendRaw(Client &client, const std::string &message);
 
        /* protocol */
        void registerClient(Client &client);
        void tryJoin(Client &client);
        void handleCAP(Client &client, const std::vector<std::string> &params);
        static std::vector<std::string> parseParams(const std::string &message,
                                                    std::string &prefix,
                                                    std::string &command);
        void handlePrivmsg(Client &client,
                           const std::string &prefix,
                           const std::vector<std::string> &params);
        void handleMessage(Client &client, const std::string &message);
        void processBuffer(Client &client);
        void receiveData(Client &client);
 
        /* bot / stress modes */
        void printHelp() const;
        void handleInput(Client &client, const std::string &input);
        void stressTick();
        void eventLoop(bool interactive);
        void runBot();
        void runStress(int amount);
 
        /* test infrastructure */
        bool readLine(Client &client, std::string &line, int timeoutMs);
        bool expect(Client &client,
                    const std::string &commands,
                    const std::string &contains,
                    int timeoutMs,
                    std::string *matched = NULL);
        bool expectNone(Client &client,
                        const std::string &commands,
                        const std::string &contains,
                        int timeoutMs);
        bool expectClosed(Client &client, int timeoutMs);
        void drain(Client &client, int quietMs);
        void drainAll(TestEnv &env);
        bool openClient(Client &client, const std::string &nick);
        bool loginClient(Client &client, const std::string &nick);
        bool joinOk(Client &client,
                    const std::string &chan,
                    const std::string &key = "");
        void check(const std::string &name, bool ok, bool soft = false);
        void testReply(const std::string &name,
                       Client &client,
                       const std::string &command,
                       const std::string &codes,
                       const std::string &contains = "",
                       bool soft = false);
 
        /* test groups, one per command */
        void testPreRegistration(TestEnv &env);
        void testPass(TestEnv &env);
        void testNick(TestEnv &env);
        void testUser(TestEnv &env);
        void testCap(TestEnv &env);
        void testJoin(TestEnv &env);
        void testPart(TestEnv &env);
        void testPrivmsg(TestEnv &env);
        void testTopic(TestEnv &env);
        void testMode(TestEnv &env);
        void testInvite(TestEnv &env);
        void testKick(TestEnv &env);
        void testMisc(TestEnv &env);
        void testQuit(TestEnv &env);
 
        std::string          _host;
        int                  _port;
        std::string          _password;
        std::string          _channel;
        Mode                 _mode;
        bool                 _running;
        int                  _nextId;
        bool                 _verbose;
        int                  _passed;
        int                  _failed;
        int                  _warned;
        long                 _stressStart;
        long                 _burstTime;
        std::vector<Client>  _clients;
        std::vector<std::string> _seen;
};
 
#endif
 