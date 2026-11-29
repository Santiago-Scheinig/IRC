// ErrorBot.cpp - tests ONLY the 56 cases that FAILED in the audit report.
//
// Build:  c++ -Wall -Wextra -Werror -std=c++98 ErrorBot.cpp -o errbot
// Run:    ./errbot <host> <port> <password> [-v] [ID ...]
//
//   ./errbot 127.0.0.1 6667 pass            run all 56
//   ./errbot 127.0.0.1 6667 pass -v A22 M07 only those two, with the full traffic
//
// Registration is sent the way HexChat does it (see login() below), then the test
// command is sent. Every test uses its own freshly registered clients with unique
// nicknames and channels, so a failure cannot contaminate the next test.
//
// The three tests that used to crash the server (A46, A51, A57) run LAST, and after
// every test the bot checks that the server still accepts connections. If it does
// not, the bot stops and tells you which test did it.

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

/* ------------------------------------------------------------------------ */
/*  globals and small helpers                                                */
/* ------------------------------------------------------------------------ */

static std::string              g_host;
static int                      g_port = 0;
static std::string              g_pass;
static bool                     g_verbose = false;

static std::vector<std::string> g_seen;     // lines skipped while waiting (shown on FAIL)
static const char               *g_id = "";
static const char               *g_desc = "";
static int                      g_passed = 0;
static int                      g_failed = 0;
static std::vector<std::string> g_failedIds;
static int                      g_counter = 0;

static long nowMs() {
    struct timeval tv;

    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000L + tv.tv_usec / 1000L);
}

static std::string uniq(const std::string &prefix) {
    std::ostringstream  oss;

    oss << prefix << ++g_counter;
    return (oss.str());
}

static std::vector<std::string> split(const std::string &s, char sep) {
    std::vector<std::string>    out;
    std::string::size_type      start = 0;

    for (;;) {
        std::string::size_type pos = s.find(sep, start);

        if (pos == std::string::npos) {
            out.push_back(s.substr(start));
            return (out);
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
}

static std::string replaceAll(std::string s, const std::string &from, const std::string &to) {
    std::string::size_type pos = 0;

    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return (s);
}

// ":server 332 nick #c :text" -> "332"      "PING :x" -> "PING"
static std::string cmdOf(const std::string &line) {
    std::string::size_type  pos = 0;

    if (!line.empty() && line[0] == ':') {
        pos = line.find(' ');
        if (pos == std::string::npos)
            return ("");
        ++pos;
    }

    std::string::size_type  end = line.find(' ', pos);

    return (line.substr(pos, end == std::string::npos ? std::string::npos : end - pos));
}

static void note(const std::string &line) {
    if (g_seen.size() >= 6)
        g_seen.erase(g_seen.begin());
    g_seen.push_back(line);
}

/* ------------------------------------------------------------------------ */
/*  connection                                                               */
/* ------------------------------------------------------------------------ */

struct Conn {
    int         fd;
    std::string buf;
    std::string nick;

    Conn() : fd(-1) {}
    ~Conn() { if (fd >= 0) ::close(fd); }

    private:
        Conn(const Conn &);
        Conn &operator=(const Conn &);
};

static bool dial(Conn &c) {
    c.fd = socket(AF_INET, SOCK_STREAM, 0);
    if (c.fd < 0)
        return (false);

    struct sockaddr_in  addr;

    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(g_port);
    if (inet_pton(AF_INET, g_host.c_str(), &addr.sin_addr) <= 0
        || connect(c.fd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) < 0) {
        ::close(c.fd);
        c.fd = -1;
        return (false);
    }
    return (true);
}

static void sendLine(Conn &c, const std::string &line) {
    if (c.fd < 0)
        return;
    if (g_verbose)
        std::cout << "   >> " << c.nick << ": " << line << std::endl;

    const std::string   data = line + "\r\n";

    send(c.fd, data.data(), data.size(), MSG_NOSIGNAL);
}

// One complete line, waiting at most `ms`. false = timeout or connection closed.
static bool readLine(Conn &c, std::string &line, int ms) {
    const long deadline = nowMs() + ms;

    for (;;) {
        std::string::size_type pos = c.buf.find('\n');

        if (pos != std::string::npos) {
            line = c.buf.substr(0, pos);
            c.buf.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r')
                line.erase(line.size() - 1);
            if (line.empty())
                continue;
            if (g_verbose)
                std::cout << "   << " << c.nick << ": " << line << std::endl;
            return (true);
        }

        if (c.fd < 0)
            return (false);

        long left = deadline - nowMs();

        if (left <= 0)
            return (false);

        fd_set          rfds;
        struct timeval  tv;

        FD_ZERO(&rfds);
        FD_SET(c.fd, &rfds);
        tv.tv_sec = left / 1000;
        tv.tv_usec = (left % 1000) * 1000;

        int r = select(c.fd + 1, &rfds, NULL, NULL, &tv);

        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0)
            return (false);

        char    tmp[2048];
        ssize_t n = recv(c.fd, tmp, sizeof(tmp), 0);

        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            note("<connection closed by server>");
            ::close(c.fd);
            c.fd = -1;
            continue;
        }
        c.buf.append(tmp, static_cast<size_t>(n));
    }
}

// Waits for a line whose command is one of `cmds` ("441|401") and that contains
// `contains`. Lines that do not match are skipped (and remembered for the report).
static bool expect(Conn &c, const std::string &cmds, const std::string &contains, int ms = 1500, std::string *got = NULL) {
    const std::vector<std::string>  alts = split(cmds, '|');
    const long                      deadline = nowMs() + ms;
    std::string                     line;

    for (;;) {
        long left = deadline - nowMs();

        if (left < 0)
            left = 0;
        if (!readLine(c, line, static_cast<int>(left)))
            return (false);

        const std::string   cmd = cmdOf(line);
        bool                match = false;

        for (size_t i = 0; i < alts.size(); ++i)
            if (cmd == alts[i])
                match = true;

        if (match && (contains.empty() || line.find(contains) != std::string::npos)) {
            if (got)
                *got = line;
            return (true);
        }
        note(line);
    }
}

static void drain(Conn &c, int ms) {
    std::string line;

    while (readLine(c, line, ms))
        ;
}

static bool serverAlive() {
    Conn probe;

    return (dial(probe));
}

/* ------------------------------------------------------------------------ */
/*  HexChat-style registration                                               */
/* ------------------------------------------------------------------------ */

// HexChat (src/common/proto-irc.c, irc_login) sends, in this order:
//     CAP LS            (newer versions: CAP LS 302)
//     PASS <password>   only when a server password is configured
//     NICK <nick>
//     USER <user> <user> <servername> :<realname>
// and sends CAP END only after the server's "CAP * LS" reply has arrived (this server
// advertises no capabilities, so there is nothing to CAP REQ first).
static void sendRegistration(Conn &c, const std::string &nick, bool withPass, const std::string &passLine) {
    c.nick = nick;
    sendLine(c, "CAP LS 302");
    if (withPass)
        sendLine(c, passLine);
    sendLine(c, "NICK " + nick);
    sendLine(c, "USER " + nick + " " + nick + " " + g_host + " :" + nick + " realname");
}

// Full login: registration, wait for the CAP LS reply, CAP END, wait for 001.
static bool login(Conn &c, const std::string &nick) {
    if (!dial(c))
        return (false);
    sendRegistration(c, nick, true, "PASS " + g_pass);
    if (!expect(c, "CAP", "LS", 2000))
        return (false);
    sendLine(c, "CAP END");
    if (!expect(c, "001", "", 3000))
        return (false);
    drain(c, 150);              // 002, 003, 004...
    return (true);
}

static bool loginAs(Conn &c, char letter) {
    return (login(c, uniq(std::string(1, letter))));
}

// JOIN and wait for our own JOIN echo (not for 366, so a missing NAMES reply (A22)
// does not break every other test), then swallow the rest of the join burst.
static bool joinChan(Conn &c, const std::string &ch) {
    sendLine(c, "JOIN " + ch);
    if (!expect(c, "JOIN", ch, 1500))
        return (false);
    drain(c, 120);
    return (true);
}

// Logs in a (and optionally b, c) and puts them all in a new channel (a is the operator).
static bool setupChan(std::string &ch, Conn &a, Conn *b = NULL, Conn *c = NULL) {
    ch = uniq("#c");
    if (!loginAs(a, 'a') || !joinChan(a, ch))
        return (false);
    if (b && (!loginAs(*b, 'b') || !joinChan(*b, ch)))
        return (false);
    if (c && (!loginAs(*c, 'c') || !joinChan(*c, ch)))
        return (false);
    drain(a, 100);
    if (b)
        drain(*b, 100);
    if (c)
        drain(*c, 100);
    return (true);
}

/* ------------------------------------------------------------------------ */
/*  reporting                                                                */
/* ------------------------------------------------------------------------ */

static void verdict(bool ok, const std::string &expected) {
    if (ok) {
        ++g_passed;
        std::cout << "[PASS] " << g_id << "  " << g_desc << std::endl;
        return;
    }
    ++g_failed;
    g_failedIds.push_back(g_id);
    std::cout << "[FAIL] " << g_id << "  " << g_desc << std::endl;
    std::cout << "         expected: " << expected << std::endl;
    if (g_seen.empty())
        std::cout << "         got     : (nothing)" << std::endl;
    for (size_t i = 0; i < g_seen.size(); ++i)
        std::cout << (i == 0 ? "         got     : " : "                   ") << g_seen[i] << std::endl;
}

static void setupFailed() {
    verdict(false, "(test setup failed: login/join did not complete)");
}

/* ------------------------------------------------------------------------ */
/*  tests that are "register, send one command, expect a reply"              */
/* ------------------------------------------------------------------------ */

// Placeholders in cmd/contains:  $ME  alice's nickname      $CH     a channel alice is in
//                                $GHOST  a nickname nobody has   $NOCH  a channel that does not exist
// tokens: comma separated replies that must arrive, in that order ("352,315").
// `contains` must appear in the first of them.
struct Simple {
    const char  *id;
    const char  *desc;
    bool        inChan;
    const char  *cmd;
    const char  *tokens;
    const char  *contains;
    bool        crash;      // used to crash the server: runs last
};

static const Simple kSimple[] = {
    // --- commands sent without parameters (parser bug) ---
    {"A10", "CAP without subcommand -> 461",            false, "CAP",                    "461", "CAP",     false},
    {"A13", "NICK without parameter -> 431",            false, "NICK",                   "431", "",        false},
    {"A20", "JOIN without channel -> 461",              false, "JOIN",                   "461", "JOIN",    false},
    {"A25", "PART without channel -> 461",              false, "PART",                   "461", "PART",    false},
    {"A29", "PRIVMSG without recipient -> 411",         false, "PRIVMSG",                "411", "",        false},
    {"A36", "TOPIC without channel -> 461",             false, "TOPIC",                  "461", "TOPIC",   false},
    {"A40", "MODE without target -> 461",               false, "MODE",                   "461", "MODE",    false},
    // --- channel does not exist: 403 instead of a disconnect ---
    {"A28", "PART of a missing channel -> 403",         false, "PART $NOCH",             "403", "$NOCH",   false},
    {"A35", "PRIVMSG to a missing channel -> 403",      false, "PRIVMSG $NOCH :hi",      "403", "$NOCH",   false},
    {"X01", "TOPIC on a missing channel -> 403",        false, "TOPIC $NOCH",            "403", "$NOCH",   false},
    {"X02", "MODE on a missing channel -> 403",         false, "MODE $NOCH +t",          "403", "$NOCH",   false},
    {"X03", "KICK on a missing channel -> 403",         false, "KICK $NOCH $GHOST",      "403", "$NOCH",   false},
    {"X04", "INVITE to a missing channel -> 403",       false, "INVITE $ME $NOCH",       "403", "$NOCH",   false},
    // --- numerics with the right parameters ---
    {"A22", "JOIN sends the names list 353 and 366",    false, "JOIN $CH",               "353,366", "",    false},
    {"A37", "TOPIC query, no topic -> 331 with channel", true, "TOPIC $CH",              "331", "$ME $CH", false},
    // --- PING / WHO / WHOIS ---
    {"A60", "PING :token -> PONG token",                false, "PING :token",            "PONG", "token",  false},
    {"M01", "PING :token -> PONG (not 421)",            false, "PING :token",            "PONG", "token",  false},
    {"M02", "PING token (no colon) -> PONG",            false, "PING token",             "PONG", "token",  false},
    {"A61", "WHO known nick -> 352 then 315",           false, "WHO $ME",                "352,315", "",    false},
    {"M03", "WHO known nick -> 352 then 315",           false, "WHO $ME",                "352,315", "",    false},
    {"M04", "WHO unknown nick -> 315",                  false, "WHO $GHOST",             "315", "",        false},
    {"A62", "WHOIS known nick -> 311, 312, 318",        false, "WHOIS $ME",              "311,312,318", "", false},
    {"M05", "WHOIS known nick -> 311, 312, 318",        false, "WHOIS $ME",              "311,312,318", "", false},
    {"M06", "WHOIS unknown nick -> 401 then 318",       false, "WHOIS $GHOST",           "401,318", "",    false},
    // --- MODE ---
    {"A41", "MODE #chan (query) -> 324",                true,  "MODE $CH",               "324", "$CH",     false},
    {"X07", "MODE +z (unknown letter) -> 472",          true,  "MODE $CH +z",            "472", "",        false},
    {"M07", "MODE +t is applied and announced",         true,  "MODE $CH +t",            "MODE", "$CH +t", false},
    {"M08", "MODE -i is applied and announced",         true,  "MODE $CH -i",            "MODE", "$CH -i", false},
    {"M09", "MODE -t is applied and announced",         true,  "MODE $CH -t",            "MODE", "$CH -t", false},
    {"M10", "MODE -k is applied and announced",         true,  "MODE $CH -k",            "MODE", "$CH -k", false},
    {"M11", "MODE -o is applied and announced",         true,  "MODE $CH -o $ME",        "MODE", "-o $ME", false},
    {"M12", "MODE -l is applied and announced",         true,  "MODE $CH -l",            "MODE", "$CH -l", false},
    // --- these three used to crash the server (SIGSEGV): they run last ---
    {"A46", "MODE +o unknown nick -> 441 (no crash)",   true,  "MODE $CH +o $GHOST",     "441", "$GHOST",  true},
    {"A51", "KICK unknown nick -> 441 (no crash)",      true,  "KICK $CH $GHOST",        "441", "$GHOST",  true},
    {"A57", "INVITE unknown nick -> 401 (no crash)",    true,  "INVITE $GHOST $CH",      "401", "$GHOST",  true}
};

static void runSimple(const Simple &s) {
    Conn        a;
    std::string ch = uniq("#c");

    if (!loginAs(a, 'a')) {
        setupFailed();
        return;
    }
    if (s.inChan && !joinChan(a, ch)) {
        setupFailed();
        return;
    }
    g_seen.clear();

    const std::string   ghost = uniq("ghost");
    const std::string   noch = uniq("#nochan");
    std::string         cmd = s.cmd;
    std::string         contains = s.contains;

    const char          *from[] = {"$ME", "$CH", "$GHOST", "$NOCH"};
    const std::string   to[] = {a.nick, ch, ghost, noch};

    for (int i = 0; i < 4; ++i) {
        cmd = replaceAll(cmd, from[i], to[i]);
        contains = replaceAll(contains, from[i], to[i]);
    }

    sendLine(a, cmd);

    const std::vector<std::string>  tokens = split(s.tokens, ',');
    bool                            ok = true;

    for (size_t i = 0; ok && i < tokens.size(); ++i)
        ok = expect(a, tokens[i], i == 0 ? contains : "", 1500);

    verdict(ok, std::string(s.tokens) + (contains.empty() ? "" : "  containing \"" + contains + "\""));
}

/* ------------------------------------------------------------------------ */
/*  tests that need several clients or a special registration                */
/* ------------------------------------------------------------------------ */

static void tA03() {                        // PASS with no parameter, before registering
    Conn c;

    if (!dial(c)) { setupFailed(); return; }
    sendLine(c, "CAP LS 302");
    sendLine(c, "PASS");
    verdict(expect(c, "461", "PASS"), "461 (and not 464)");
}

static void tA05() {                        // NICK + USER without PASS must not register
    Conn c;

    if (!dial(c)) { setupFailed(); return; }
    sendRegistration(c, uniq("n"), false, "");
    expect(c, "CAP", "LS", 1000);
    sendLine(c, "CAP END");
    g_seen.clear();
    verdict(!expect(c, "001", "", 1200), "no 001 (a 464 or a closed connection is fine)");
}

static void tE19() {                        // empty PASS must not authenticate
    Conn c;

    if (!dial(c)) { setupFailed(); return; }
    sendLine(c, "CAP LS 302");
    sendLine(c, "PASS ");
    bool got461 = expect(c, "461", "", 1500);

    const std::string nick = uniq("n");

    sendLine(c, "NICK " + nick);
    sendLine(c, "USER " + nick + " " + nick + " " + g_host + " :x");
    g_seen.clear();
    bool no001 = !expect(c, "001", "", 1200);

    verdict(got461 && no001, "461 for the empty PASS, and then NO 001 after NICK/USER");
}

static void tA12() {                        // "CAP * LS" is accepted
    Conn c;

    if (!loginAs(c, 'a')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(c, "CAP * LS");

    std::string got;

    verdict(expect(c, "CAP|410", "", 1500, &got) && cmdOf(got) == "CAP", "CAP ... LS (not 410)");
}

static void tC02() {                        // "CAP * END" is accepted (no reply, no 410)
    Conn c;

    if (!loginAs(c, 'a')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(c, "CAP * END");
    sendLine(c, "CAP LS");

    std::string got;

    verdict(expect(c, "CAP|410", "", 1500, &got) && cmdOf(got) == "CAP", "no 410: the first reply must be the CAP LS answer");
}

static void tA16() {                        // NICK change reaches the channel members
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a, &b)) { setupFailed(); return; }

    const std::string newNick = uniq("n");

    g_seen.clear();
    sendLine(b, "NICK " + newNick);
    verdict(expect(a, "NICK", newNick), "NICK ... " + newNick + " received by the other member");
}

static void tA24() {                        // JOIN 0 sends PART and keeps the channel alive
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a, &b)) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "JOIN 0");

    bool ok = expect(b, "PART", a.nick, 1500);

    sendLine(b, "TOPIC " + ch);
    ok = ok && expect(b, "331", ch, 1500);
    verdict(ok, "PART " + ch + " seen by the other member, and the channel still exists (331)");
}

static void tX09() {                        // JOIN 0 as the only member
    Conn        a;
    std::string ch;

    if (!setupChan(ch, a)) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "JOIN 0");
    verdict(expect(a, "PART", ch), "PART " + ch + " sent back to the user");
}

static void tA39() {                        // without +t any member may change the topic
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a, &b)) { setupFailed(); return; }
    g_seen.clear();
    sendLine(b, "TOPIC " + ch + " :member topic");
    verdict(expect(a, "TOPIC", "member topic"), "TOPIC from a non-operator accepted (no 482)");
}

static void tA42() {                        // +i
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(b, 'b')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "MODE " + ch + " +i");

    bool ok = expect(a, "MODE", "+i");

    sendLine(b, "JOIN " + ch);
    ok = ok && expect(b, "473", ch);
    verdict(ok, "MODE +i announced, then JOIN from outside -> 473");
}

static void tA43() {                        // +k
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(b, 'b')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "MODE " + ch + " +k secret");

    bool ok = expect(a, "MODE", "+k");

    sendLine(b, "JOIN " + ch + " wrongkey");
    ok = ok && expect(b, "475", ch);
    verdict(ok, "MODE +k announced, then JOIN with a wrong key -> 475");
}

static void tA44() {                        // +l
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(b, 'b')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "MODE " + ch + " +l 1");

    bool ok = expect(a, "MODE", "+l");

    sendLine(b, "JOIN " + ch);
    ok = ok && expect(b, "471", ch);
    verdict(ok, "MODE +l 1 announced, then JOIN into the full channel -> 471");
}

static void tA55() {                        // only operators invite
    Conn        a, b, c;
    std::string ch;

    if (!setupChan(ch, a, &b) || !loginAs(c, 'c')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(b, "INVITE " + c.nick + " " + ch);
    verdict(expect(b, "482", ch), "482 for INVITE from a non-operator");
}

static void tA58() {                        // 341 for the inviter
    Conn        a, d;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(d, 'd')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "INVITE " + d.nick + " " + ch);
    verdict(expect(a, "341", d.nick + " " + ch), "341 " + d.nick + " " + ch + " for the inviter");
}

static void tX05() {                        // 341 for the inviter AND INVITE for the target
    Conn        a, d;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(d, 'd')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "INVITE " + d.nick + " " + ch);

    bool ok = expect(a, "341", d.nick);

    ok = expect(d, "INVITE", ch) && ok;
    verdict(ok, "341 for the inviter and INVITE " + ch + " for the target");
}

static void tA66() {                        // QUIT reason reaches the others
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a, &b)) { setupFailed(); return; }
    g_seen.clear();
    sendLine(b, "QUIT :bye bye");
    verdict(expect(a, "QUIT", "bye bye"), "QUIT :bye bye (not \"Client Quit\")");
}

static void tA68() {                        // abrupt TCP close, then a new user joins
    Conn        a, b, c;
    std::string ch;

    if (!setupChan(ch, a, &b)) { setupFailed(); return; }
    ::close(b.fd);                          // no QUIT: the connection just vanishes
    b.fd = -1;
    usleep(300000);                         // let the server notice

    if (!loginAs(c, 'c') || !joinChan(c, ch)) { setupFailed(); return; }
    g_seen.clear();

    bool ok = expect(a, "JOIN", c.nick);

    sendLine(a, "PRIVMSG " + ch + " :ping");
    ok = ok && expect(c, "PRIVMSG", "ping");
    verdict(ok, "the old member sees the new JOIN and the channel still works both ways");
}

static void tE14() {                        // QUIT of one member must not break the channel
    Conn        a, b, c;
    std::string ch;

    if (!setupChan(ch, a, &b, &c)) { setupFailed(); return; }
    g_seen.clear();
    sendLine(b, "QUIT");

    bool ok = expect(a, "QUIT", b.nick);

    sendLine(a, "PRIVMSG " + ch + " :still here");
    ok = ok && expect(c, "PRIVMSG", "still here");
    verdict(ok, "QUIT announced, and the remaining members can still talk");
}

static void tE11() {                        // 332 carries the channel name
    Conn        a;
    std::string ch;

    if (!setupChan(ch, a)) { setupFailed(); return; }
    sendLine(a, "TOPIC " + ch + " :hello");
    if (!expect(a, "TOPIC", "hello")) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "TOPIC " + ch);
    verdict(expect(a, "332", ch + " :hello"), "332 " + a.nick + " " + ch + " :hello");
}

static void tE12() {                        // 441 for KICK of someone who is not in the channel
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(b, 'b')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "KICK " + ch + " " + b.nick);
    verdict(expect(a, "441", b.nick + " " + ch), "441 with \"" + b.nick + " " + ch + "\"");
}

static void tX06() {                        // 441 for MODE +o on someone who is not in the channel
    Conn        a, b;
    std::string ch;

    if (!setupChan(ch, a) || !loginAs(b, 'b')) { setupFailed(); return; }
    g_seen.clear();
    sendLine(a, "MODE " + ch + " +o " + b.nick);
    verdict(expect(a, "441", b.nick + " " + ch), "441 with \"" + b.nick + " " + ch + "\"");
}

struct Custom {
    const char  *id;
    const char  *desc;
    void        (*fn)();
};

static const Custom kCustom[] = {
    {"A03", "PASS without parameter -> 461",                    tA03},
    {"A05", "NICK/USER without PASS must not register",         tA05},
    {"E19", "empty PASS must not authenticate",                 tE19},
    {"A12", "CAP * LS is accepted",                             tA12},
    {"C02", "CAP * END is accepted",                            tC02},
    {"A16", "NICK change is announced to the channel",          tA16},
    {"A24", "JOIN 0 sends PART, channel survives",              tA24},
    {"X09", "JOIN 0 as the only member sends PART",             tX09},
    {"A39", "non-operator may set the topic without +t",        tA39},
    {"A42", "+i blocks uninvited users (473)",                  tA42},
    {"A43", "+k blocks a wrong key (475)",                      tA43},
    {"A44", "+l blocks when full (471)",                        tA44},
    {"A55", "INVITE by a non-operator -> 482",                  tA55},
    {"A58", "INVITE gives the inviter 341",                     tA58},
    {"X05", "INVITE: 341 to inviter + INVITE to target",        tX05},
    {"A66", "QUIT :reason reaches the other members",           tA66},
    {"A68", "abrupt disconnect leaves no stale member",         tA68},
    {"E14", "QUIT of a member keeps the channel usable",        tE14},
    {"E11", "TOPIC query -> 332 with channel name",             tE11},
    {"E12", "KICK of a non-member -> 441 with params",          tE12},
    {"X06", "MODE +o of a non-member -> 441 with params",       tX06}
};

/* ------------------------------------------------------------------------ */
/*  runner                                                                   */
/* ------------------------------------------------------------------------ */

static std::vector<std::string> g_only;     // IDs given on the command line (empty = all)
static std::vector<std::string> g_notRun;
static bool                     g_serverDown = false;

static bool selected(const std::string &id) {
    if (g_only.empty())
        return (true);
    for (size_t i = 0; i < g_only.size(); ++i)
        if (g_only[i] == id)
            return (true);
    return (false);
}

// After each test: is the server still there? If not, stop and say who did it.
static void afterTest(const std::string &id) {
    if (serverAlive())
        return;
    g_serverDown = true;
    std::cout << "[!!] The server is not accepting connections after " << id
              << ": it probably crashed. Restart it and rerun the remaining IDs." << std::endl;
}

static void runAll() {
    const size_t    nSimple = sizeof(kSimple) / sizeof(kSimple[0]);
    const size_t    nCustom = sizeof(kCustom) / sizeof(kCustom[0]);

    // pass 1: everything that does not crash; pass 2: the crash candidates
    for (int pass = 0; pass < 2; ++pass) {

        if (pass == 0) {
            for (size_t i = 0; i < nCustom; ++i) {
                if (!selected(kCustom[i].id))
                    continue;
                if (g_serverDown) { g_notRun.push_back(kCustom[i].id); continue; }
                g_id = kCustom[i].id;
                g_desc = kCustom[i].desc;
                g_seen.clear();
                kCustom[i].fn();
                afterTest(g_id);
            }
        }

        for (size_t i = 0; i < nSimple; ++i) {
            if (kSimple[i].crash != (pass == 1) || !selected(kSimple[i].id))
                continue;
            if (g_serverDown) { g_notRun.push_back(kSimple[i].id); continue; }
            g_id = kSimple[i].id;
            g_desc = kSimple[i].desc;
            g_seen.clear();
            runSimple(kSimple[i]);
            afterTest(g_id);
        }
    }
}

int main(int argc, char **argv) {
    signal(SIGPIPE, SIG_IGN);

    if (argc < 4) {
        std::cerr << "usage: " << argv[0] << " <host> <port> <password> [-v] [ID ...]" << std::endl;
        return (2);
    }
    g_host = argv[1];
    g_port = std::atoi(argv[2]);
    g_pass = argv[3];

    for (int i = 4; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "-v")
            g_verbose = true;
        else {
            for (size_t k = 0; k < arg.size(); ++k)
                arg[k] = static_cast<char>(std::toupper(static_cast<unsigned char>(arg[k])));
            g_only.push_back(arg);
        }
    }

    if (g_port <= 0 || !serverAlive()) {
        std::cerr << "cannot connect to " << g_host << ":" << g_port << std::endl;
        return (2);
    }

    runAll();

    std::cout << std::endl << "=== " << g_passed << " passed, " << g_failed << " failed";
    if (!g_notRun.empty())
        std::cout << ", " << g_notRun.size() << " not run (server down)";
    std::cout << " ===" << std::endl;

    if (!g_failedIds.empty()) {
        std::cout << "failed:";
        for (size_t i = 0; i < g_failedIds.size(); ++i)
            std::cout << " " << g_failedIds[i];
        std::cout << std::endl;
    }
    if (!g_notRun.empty()) {
        std::cout << "not run:";
        for (size_t i = 0; i < g_notRun.size(); ++i)
            std::cout << " " << g_notRun[i];
        std::cout << std::endl;
    }
    return (g_failed == 0 && g_notRun.empty() ? 0 : 1);
}