
#!/usr/bin/env bash

# ============================================================
# IRC SERVER REGRESSION TEST
# Usage: ./test_irc.sh [HOST] [PORT]
# Example: ./test_irc.sh 127.0.0.1 6667
#
# Requires: bash, nc, grep
# ============================================================

HOST="${1:-127.0.0.1}"
PORT="${2:-6667}"
PASSWORD="${3:-}"

DELAY="${DELAY:-1}"
TMP=$(mktemp -d)

declare -A FD
declare -A PID

PASS=0
FAIL=0
TOTAL=0

# ------------------------------------------------------------
# Cleanup
# ------------------------------------------------------------

cleanup() {
    echo
    echo "Cleaning up clients..."

    for name in "${!FD[@]}"; do
        eval "exec ${FD[$name]}>&-" 2>/dev/null || true
    done

    for name in "${!PID[@]}"; do
        kill "${PID[$name]}" 2>/dev/null || true
    done

    sleep 0.2
    rm -rf "$TMP"
}

trap cleanup EXIT INT TERM

# ------------------------------------------------------------
# Client management
# ------------------------------------------------------------

start_client() {
    local name="$1"

    mkfifo "$TMP/$name.in"
    touch "$TMP/$name.log"

    nc "$HOST" "$PORT" < "$TMP/$name.in" > "$TMP/$name.log" 2>&1 &
    PID[$name]=$!

    local fd
    exec {fd}>"$TMP/$name.in"
    FD[$name]=$fd

    echo "[CONNECT] $name"
}

send() {
    local name="$1"
    shift

    printf '%s\r\n' "$*" >&"${FD[$name]}"

    echo "[$name -> SERVER] $*"
}

register_client() {
    local name="$1"

    echo
    echo "[REGISTER] $name"

    send "$name" "PASS $PASSWORD"
    send "$name" "NICK $name"
    send "$name" "USER $name 0 * :$name"
    send "$name" "CAP END"

    wait_server
}

wait_server() {
    sleep "$DELAY"
}

# ------------------------------------------------------------
# Test reporting
# ------------------------------------------------------------

check() {
    local name="$1"
    local pattern="$2"
    local description="$3"

    TOTAL=$((TOTAL + 1))

    if grep -aEq "$pattern" "$TMP/$name.log"; then
        echo "[PASS] $description"
        PASS=$((PASS + 1))
    else
        echo "[FAIL] $description"
        echo "       Expected pattern: $pattern"
        FAIL=$((FAIL + 1))
    fi
}

check_absent() {
    local name="$1"
    local pattern="$2"
    local description="$3"

    TOTAL=$((TOTAL + 1))

    if grep -aEq "$pattern" "$TMP/$name.log"; then
        echo "[FAIL] $description"
        FAIL=$((FAIL + 1))
    else
        echo "[PASS] $description"
        PASS=$((PASS + 1))
    fi
}

section() {
    echo
    echo "============================================================"
    echo " $1"
    echo "============================================================"
}

# ============================================================
# 1. CONNECT CLIENTS
# ============================================================

section "CONNECTING CLIENTS"

start_client alice
start_client bob
start_client charlie

wait_server

# ============================================================
# 2. REGISTRATION
# ============================================================

section "REGISTRATION"

register_client alice
register_client bob
register_client charlie

check alice ' 001 alice ' "Alice receives RPL_WELCOME"
check bob ' 001 bob ' "Bob receives RPL_WELCOME"
check charlie ' 001 charlie ' "Charlie receives RPL_WELCOME"

check alice ' 002 alice ' "Alice receives RPL_YOURHOST"
check alice ' 003 alice ' "Alice receives RPL_CREATED"
check alice ' 004 alice ' "Alice receives RPL_MYINFO"

# ============================================================
# 3. JOIN
# ============================================================

section "JOIN"

send alice "JOIN #test"
wait_server

check alice 'JOIN :?#test|JOIN #test' "Alice receives JOIN"
check alice ' 353 alice ' "Alice receives RPL_NAMREPLY"
check alice ' 366 alice ' "Alice receives RPL_ENDOFNAMES"

send bob "JOIN #test"
wait_server

check alice 'bob!.*JOIN' "Alice receives Bob JOIN"
check bob 'JOIN :?#test|JOIN #test' "Bob receives JOIN"

send charlie "JOIN #test"
wait_server

check alice 'charlie!.*JOIN' "Alice receives Charlie JOIN"
check bob 'charlie!.*JOIN' "Bob receives Charlie JOIN"

# ============================================================
# 4. TOPIC
# ============================================================

section "TOPIC"

send alice "TOPIC #test"
wait_server

check alice ' 331 alice #test ' "Empty topic returns RPL_NOTOPIC"

send alice "TOPIC #test :Testing IRC server"
wait_server

check alice 'alice!.*TOPIC #test :Testing IRC server' \
    "Alice receives TOPIC broadcast"

check bob 'alice!.*TOPIC #test :Testing IRC server' \
    "Bob receives TOPIC broadcast"

check charlie 'alice!.*TOPIC #test :Testing IRC server' \
    "Charlie receives TOPIC broadcast"

send bob "TOPIC #test"
wait_server

check bob ' 332 bob #test :Testing IRC server' \
    "Bob receives RPL_TOPIC"

send alice "TOPIC #test :"
wait_server

check bob 'alice!.*TOPIC #test' \
    "Topic removal is broadcast"

# ============================================================
# 5. PRIVMSG
# ============================================================

section "PRIVMSG"

send alice "PRIVMSG bob :Hello Bob!"
wait_server

check bob 'alice!.*PRIVMSG bob :Hello Bob!' \
    "Private message reaches Bob"

check_absent charlie 'alice!.*PRIVMSG bob :Hello Bob!' \
    "Private message is not delivered to Charlie"

send bob "PRIVMSG #test :Hello channel!"
wait_server

check alice 'bob!.*PRIVMSG #test :Hello channel!' \
    "Channel message reaches Alice"

check charlie 'bob!.*PRIVMSG #test :Hello channel!' \
    "Channel message reaches Charlie"

# ============================================================
# 6. INVITE
# ============================================================

section "INVITE"

# Charlie is already in #test, so use a separate channel.
send alice "JOIN #invite"
wait_server

send alice "INVITE bob #invite"
wait_server

check alice ' 341 alice bob #invite' \
    "Inviter receives RPL_INVITING"

check bob 'alice!.*INVITE bob :?#invite' \
    "Invited user receives INVITE notification"

check_absent charlie 'alice!.*INVITE bob' \
    "Unrelated client does not receive INVITE"

# Invite a nonexistent nickname
send alice "INVITE nobody #invite"
wait_server

check alice ' 401 alice nobody ' \
    "INVITE nonexistent user returns ERR_NOSUCHNICK"

# Invite to nonexistent channel
send alice "INVITE bob #doesnotexist"
wait_server

check alice ' 403 alice #doesnotexist ' \
    "INVITE nonexistent channel returns ERR_NOSUCHCHANNEL"

# ============================================================
# 7. KICK
# ============================================================

section "KICK"

send alice "KICK #test bob :Testing KICK"
wait_server

check alice 'alice!.*KICK #test bob :Testing KICK' \
    "KICK is delivered to Alice"

check bob 'alice!.*KICK #test bob :Testing KICK' \
    "KICK is delivered to Bob"

check charlie 'alice!.*KICK #test bob :Testing KICK' \
    "KICK is delivered to Charlie"

# Bob should no longer receive channel messages.
send alice "PRIVMSG #test :After kick"
wait_server

check_absent bob 'After kick' \
    "Kicked user no longer receives channel messages"

# ============================================================
# 8. KICK ERRORS
# ============================================================

section "KICK ERROR HANDLING"

send alice "KICK #test nobody :Invalid user"
wait_server

check alice ' 401 alice nobody ' \
    "KICK nonexistent user returns ERR_NOSUCHNICK"

send alice "KICK #doesnotexist bob :Invalid channel"
wait_server

check alice ' 403 alice #doesnotexist ' \
    "KICK nonexistent channel returns ERR_NOSUCHCHANNEL"

# ============================================================
# 9. TOPIC ERRORS
# ============================================================

section "TOPIC ERROR HANDLING"

send alice "TOPIC #doesnotexist"
wait_server

check alice ' 403 alice #doesnotexist ' \
    "TOPIC nonexistent channel returns ERR_NOSUCHCHANNEL"


# ============================================================
# 10. MODE TESTS
# ============================================================

section "MODE: INITIAL SETUP"

send alice "JOIN #mode"
wait_server

send bob "JOIN #mode"
wait_server

check alice 'JOIN #mode|JOIN :#mode' \
    "Alice joins #mode"

check bob 'JOIN #mode|JOIN :#mode' \
    "Bob joins #mode"

# ------------------------------------------------------------
# MODE +i / -i : INVITE ONLY
# ------------------------------------------------------------

section "MODE +i / -i"

send alice "MODE #mode +i"
wait_server

check alice 'alice!.*MODE #mode \+i' \
    "MODE +i broadcast to Alice"

check bob 'alice!.*MODE #mode \+i' \
    "MODE +i broadcast to Bob"

# Charlie should be unable to join.
send charlie "JOIN #mode"
wait_server

check charlie ' 473 charlie #mode ' \
    "Invite-only channel rejects Charlie"

# Invite Charlie.
send alice "INVITE charlie #mode"
wait_server

check charlie 'alice!.*INVITE charlie :?#mode' \
    "Charlie receives invitation"

send charlie "JOIN #mode"
wait_server

check charlie 'JOIN #mode|JOIN :#mode' \
    "Invited Charlie can join +i channel"

# Disable invite-only.
send alice "MODE #mode -i"
wait_server

check alice 'alice!.*MODE #mode -i' \
    "MODE -i broadcast to Alice"

check bob 'alice!.*MODE #mode -i' \
    "MODE -i broadcast to Bob"

# ------------------------------------------------------------
# MODE +t / -t : TOPIC RESTRICTION
# ------------------------------------------------------------

section "MODE +t / -t"

send alice "MODE #mode +t"
wait_server

check bob 'alice!.*MODE #mode \+t' \
    "MODE +t broadcast to Bob"

# Bob is not an operator.
send bob "TOPIC #mode :Bob topic attempt"
wait_server

check bob ' 482 bob #mode ' \
    "Non-operator cannot change topic with +t"

# Operator can change topic.
send alice "TOPIC #mode :Operator topic"
wait_server

check bob 'alice!.*TOPIC #mode :Operator topic' \
    "Operator can change topic with +t"

# Disable topic restriction.
send alice "MODE #mode -t"
wait_server

# Bob can now change topic.
send bob "TOPIC #mode :Bob topic allowed"
wait_server

check alice 'bob!.*TOPIC #mode :Bob topic allowed' \
    "Non-operator can change topic with -t"

# ------------------------------------------------------------
# MODE +o / -o : OPERATOR STATUS
# ------------------------------------------------------------

section "MODE +o / -o"

send alice "MODE #mode +o bob"
wait_server

check alice 'alice!.*MODE #mode \+o bob' \
    "MODE +o broadcast to Alice"

check bob 'alice!.*MODE #mode \+o bob' \
    "MODE +o broadcast to Bob"

# Bob is now an operator.
send bob "MODE #mode +t"
wait_server

check alice 'bob!.*MODE #mode \+t' \
    "New operator can change channel modes"

send bob "MODE #mode -t"
wait_server

# Alice removes Bob's operator status.
send alice "MODE #mode -o bob"
wait_server

check bob 'alice!.*MODE #mode -o bob' \
    "MODE -o broadcast to Bob"

# Bob should no longer have operator permissions.
send bob "MODE #mode +t"
wait_server

check bob ' 482 bob #mode ' \
    "Revoked operator cannot change channel modes"

# Bob should also be unable to grant operator status.
send bob "MODE #mode +o charlie"
wait_server

check bob ' 482 bob #mode ' \
    "Non-operator cannot grant operator status"

# ------------------------------------------------------------
# MODE +k / -k : CHANNEL KEY
# ------------------------------------------------------------

section "MODE +k / -k"

send alice "MODE #mode +k secret123"
wait_server

check alice 'alice!.*MODE #mode \+k secret123' \
    "MODE +k broadcast to Alice"

check bob 'alice!.*MODE #mode \+k secret123' \
    "MODE +k broadcast to Bob"

# Remove Charlie from the channel so he can test JOIN.
send alice "KICK #mode charlie :Testing channel key"
wait_server

# Missing key.
send charlie "JOIN #mode"
wait_server

check charlie ' 475 charlie #mode ' \
    "JOIN without key returns ERR_BADCHANNELKEY"

# Incorrect key.
send charlie "JOIN #mode wrongkey"
wait_server

check charlie ' 475 charlie #mode ' \
    "JOIN with incorrect key returns ERR_BADCHANNELKEY"

# Correct key.
send charlie "JOIN #mode secret123"
wait_server

check charlie 'JOIN #mode|JOIN :#mode' \
    "JOIN with correct key succeeds"

# Remove the channel key.
send alice "MODE #mode -k secret123"
wait_server

check bob 'alice!.*MODE #mode -k' \
    "MODE -k broadcast to Bob"

# ------------------------------------------------------------
# MODE +l / -l : USER LIMIT
# ------------------------------------------------------------

section "MODE +l / -l"

# Remove Charlie again. Alice and Bob remain.
send alice "KICK #mode charlie :Testing channel limit"
wait_server

# Set limit to two.
send alice "MODE #mode +l 2"
wait_server

check alice 'alice!.*MODE #mode \+l 2' \
    "MODE +l broadcast to Alice"

check bob 'alice!.*MODE #mode \+l 2' \
    "MODE +l broadcast to Bob"

# Alice and Bob already occupy both slots.
send charlie "JOIN #mode"
wait_server

check charlie ' 471 charlie #mode ' \
    "Channel limit rejects additional member"

# Remove limit.
send alice "MODE #mode -l"
wait_server

check bob 'alice!.*MODE #mode -l' \
    "MODE -l broadcast to Bob"

# Charlie should now be able to join.
send charlie "JOIN #mode"
wait_server

check charlie 'JOIN #mode|JOIN :#mode' \
    "JOIN succeeds after removing channel limit"

# ------------------------------------------------------------
# MODE QUERY
# ------------------------------------------------------------

section "MODE QUERY"

send alice "MODE #mode"
wait_server

check alice ' 324 alice #mode ' \
    "MODE query returns RPL_CHANNELMODEIS"

# ------------------------------------------------------------
# MODE ERROR HANDLING
# ------------------------------------------------------------

section "MODE ERROR HANDLING"

# Nonexistent channel.
send alice "MODE #doesnotexist +i"
wait_server

check alice ' 403 alice #doesnotexist ' \
    "MODE nonexistent channel returns ERR_NOSUCHCHANNEL"

# Nonexistent target nickname.
send alice "MODE #mode +o nobody"
wait_server

check alice ' 401 alice nobody ' \
    "MODE nonexistent nickname returns ERR_NOSUCHNICK"

# Invalid channel mode.
send alice "MODE #mode +z"
wait_server

check alice ' 472 alice z ' \
    "Unsupported channel mode returns ERR_UNKNOWNMODE"

# ------------------------------------------------------------
# MODE TEST SUMMARY
# ------------------------------------------------------------

section "MODE TESTS COMPLETED"

echo "MODE tests finished."


# ============================================================
# 11. UNKNOWN COMMAND
# ============================================================

section "UNKNOWN COMMAND"

send alice "THISCOMMANDDOESNOTEXIST"
wait_server

check alice ' 421 alice THISCOMMANDDOESNOTEXIST ' \
    "Unknown command returns ERR_UNKNOWNCOMMAND"

# PART and WHO intentionally not tested.

# ============================================================
# 12. QUIT
# ============================================================

section "QUIT"

# Alice and Charlie still share #test.
send alice "QUIT :Goodbye!"
wait_server

check charlie 'alice!.*QUIT :Goodbye!' \
    "Charlie receives Alice QUIT notification"

check_absent charlie 'ERROR :Closing Link:.*Goodbye!' \
    "Charlie does not receive Alice's ERROR message"

# ============================================================
# 13. FINAL LOGS
# ============================================================

section "ALICE LOG"

cat "$TMP/alice.log"

section "BOB LOG"

cat "$TMP/bob.log"

section "CHARLIE LOG"

cat "$TMP/charlie.log"

# ============================================================
# SUMMARY
# ============================================================

section "TEST SUMMARY"

echo "Total:  $TOTAL"
echo "Passed: $PASS"
echo "Failed: $FAIL"

if [ "$FAIL" -eq 0 ]; then
    echo
    echo "ALL TESTS PASSED!"
else
    echo
    echo "SOME TESTS FAILED."
    echo "Review the client logs above."
fi

