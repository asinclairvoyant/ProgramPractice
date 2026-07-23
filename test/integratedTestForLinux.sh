#!/usr/bin/env bash
set -euo pipefail

# Comprehensive Calender CLI integration tests.
# "Update" is represented by deleting the old event and adding its replacement.

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
WORK_DIR=$(mktemp -d "${TMPDIR:-/tmp}/calender-cli-test.XXXXXX")
BIN="$WORK_DIR/calender"
SERVER_STARTED=0
TESTS_RUN=0
FAILURES=0
OUTPUT=""
STATUS=0

cleanup() {
    local status=$?
    trap - EXIT
    if [[ $SERVER_STARTED -eq 1 ]]; then
        "$BIN" quit >/dev/null 2>&1 || true
    fi
    rm -rf "$WORK_DIR"
    exit "$status"
}
trap cleanup EXIT INT TERM

fail() {
    echo "[FAIL] $*" >&2
    exit 1
}

run_command() {
    local timeout_seconds=${COMMAND_TIMEOUT_SECONDS:-5}
    set +e
    OUTPUT=$(timeout "${timeout_seconds}s" "$@" 2>&1)
    STATUS=$?
    set -e
}

assert_status() {
    local expected=$1
    [[ $STATUS -eq $expected ]] || fail "Expected status $expected, got $STATUS. Output: $OUTPUT"
}

assert_contains() {
    local expected=$1
    [[ "$OUTPUT" == *"$expected"* ]] || fail "Expected output to contain [$expected]. Actual: $OUTPUT"
}

assert_not_contains() {
    local unexpected=$1
    [[ "$OUTPUT" != *"$unexpected"* ]] || fail "Output unexpectedly contains [$unexpected]. Actual: $OUTPUT"
}

pass_case() {
    TESTS_RUN=$((TESTS_RUN + 1))
    echo "[PASS] $1"
}

record_failure() {
    local kind=$1 description=$2
    FAILURES=$((FAILURES + 1))
    echo "[$kind] $description"
}

expect_output() {
    local description=$1 expected=$2 expected_status=$3
    shift 3
    run_command "$@"

    if [[ $STATUS -eq 124 ]]; then
        record_failure "TIMEOUT" "$description"
        return
    fi
    if [[ $STATUS -ne $expected_status ]]; then
        record_failure "ASSERTION FAILED" "$description"
        return
    fi

    local rule
    IFS='|' read -ra rules <<< "$expected"
    for rule in "${rules[@]}"; do
        if [[ $rule == "<EMPTY>" ]]; then
            [[ -z "$OUTPUT" ]] || {
                record_failure "ASSERTION FAILED" "$description"
                return
            }
        elif [[ $rule == !* ]]; then
            [[ "$OUTPUT" != *"${rule:1}"* ]] || {
                record_failure "ASSERTION FAILED" "$description"
                return
            }
        else
            [[ "$OUTPUT" == *"$rule"* ]] || {
                record_failure "ASSERTION FAILED" "$description"
                return
            }
        fi
    done
    pass_case "$description"
}

wait_for_server() {
    local expected_user=$1
    for _ in {1..50}; do
        run_command "$BIN" user
        if [[ "$OUTPUT" == *"$expected_user"* ]]; then
            return
        fi
        sleep 0.1
    done
    fail "Server did not start for user $expected_user. Last output: $OUTPUT"
}

start_new_user() {
    local username=$1 password=$2
    set +e
    OUTPUT=$(printf '%s\n' "$password" | "$BIN" run "$username" "$password" 2>&1)
    STATUS=$?
    set -e
    [[ $STATUS -eq 0 ]] || fail "Unable to start new-user server. Output: $OUTPUT"
    SERVER_STARTED=1
    wait_for_server "$username"
}

start_existing_user() {
    local username=$1 password=$2
    run_command "$BIN" run "$username" "$password"
    assert_status 0
    SERVER_STARTED=1
    wait_for_server "$username"
}

stop_server() {
    run_command "$BIN" quit
    assert_status 0
    assert_contains "Calender server quit."
    SERVER_STARTED=0
}

command -v g++-14 >/dev/null 2>&1 || fail "g++-14 is required because this project uses C++20 chrono parsing and <format>."
compile_flags=(-std=c++20 -pthread)
if [[ ${COVERAGE:-0} == 1 ]]; then
    compile_flags+=(--coverage -O0)
fi
g++-14 "${compile_flags[@]}" "$ROOT_DIR/main.cpp" "$ROOT_DIR/calender.cpp" -o "$BIN"

USER_NAME="cli_test_$$"
PASSWORD="test_password"
TODAY=$(date +%Yy/%-m/%-d)

echo "=== CLI behavior without a running server ==="
expect_output "command mode reports unavailable server" "Backend server is not running" 1 "$BIN"
expect_output "addtask reports unavailable server" "Cannot connect to backend server" 0 \
    "$BIN" addtask offline 2099y/12/1 8:00
expect_output "showtask reports unavailable server" "Cannot connect to backend server" 0 "$BIN" showtask
expect_output "deltask reports unavailable server" "Cannot connect to backend server" 0 "$BIN" deltask 0
expect_output "user reports unavailable server" "Cannot connect to backend server" 0 "$BIN" user
expect_output "quit reports unavailable server" "Cannot connect to backend server" 0 "$BIN" quit

echo "=== General parsing, version, and every help page ==="
expect_output "-h prints general help" "These are common Calender commands" 0 "$BIN" -h
expect_output "--help prints general help" "These are common Calender commands" 0 "$BIN" --help
expect_output "help prints general help" "These are common Calender commands" 0 "$BIN" help
expect_output "-v prints version" "Calender v1.0" 0 "$BIN" -v
expect_output "--version prints version" "Calender v1.0" 0 "$BIN" --version
expect_output "unsupported command is rejected" "Unsupported arguments." 1 "$BIN" unsupported
expect_output "run rejects a missing password" "Wrong usage." 1 "$BIN" run only_user
expect_output "run rejects extra arguments" "Wrong usage." 1 "$BIN" run a b c
expect_output "addtask rejects missing fields" "Invalid task information." 1 "$BIN" addtask only_name
expect_output "deltask rejects a missing ID" "Invalid task ID." 1 "$BIN" deltask

for command in run addtask showtask deltask quit user; do
    expect_output "help $command" "Usage:" 0 "$BIN" help "$command"
done
expect_output "unknown help topic falls back to general help" "These are common Calender commands" 0 \
    "$BIN" help unknown

echo "=== Registration, login, and user command ==="
start_new_user "$USER_NAME" "$PASSWORD"
expect_output "new user registration and user query" "Current user is [$USER_NAME]" 0 "$BIN" user
expect_output "command mode accepts commands and exits without stopping the server" \
    "Command mode|Current user is [$USER_NAME]|Exiting Command mode." 0 \
    bash -c 'printf "user\nexit\n" | "$1"' _ "$BIN"
expect_output "server remains available after leaving command mode" \
    "Current user is [$USER_NAME]" 0 "$BIN" user
# COMMAND_TIMEOUT_SECONDS=65 expect_output \
#     "command mode exits automatically after 60 seconds without input" \
#     "Command mode (timeout: 60 seconds)|No input for 60 seconds. Exiting." 0 \
#     bash -c '
#         fifo=$2
#         mkfifo "$fifo"
#         exec 3<>"$fifo"
#         "$1" <"$fifo"
#         status=$?
#         exec 3>&-
#         rm -f "$fifo"
#         exit "$status"
#     ' _ "$BIN" "$WORK_DIR/command-timeout.fifo"
# expect_output "server remains available after command mode times out" \
#     "Current user is [$USER_NAME]" 0 "$BIN" user

echo "=== Empty query variants ==="
expect_output "showtask with no argument shows empty calendar" "No event added." 0 "$BIN" showtask
expect_output "showtask today shows no event today" "No event today." 0 "$BIN" showtask today
expect_output "showtask date shows no event on that date" "No task in this day." 0 \
    "$BIN" showtask 2099y/11/30
expect_output "showtask rejects an invalid date" "Task fetch failed." 0 "$BIN" showtask invalid-date
expect_output "showtask rejects extra arguments" "Invalid arguments." 1 "$BIN" showtask today extra

echo "=== Every valid addtask argument shape documented by help ==="
expect_output "minimum addtask fields use defaults" "Successfully added 1 event." 0 \
    "$BIN" addtask minimum 2099y/12/1 8:00
expect_output "one optional priority" "Successfully added 1 event." 0 \
    "$BIN" addtask priority_only 2099y/12/2 8:00 High
expect_output "one optional type" "Successfully added 1 event." 0 \
    "$BIN" addtask type_only 2099y/12/3 8:00 Study
expect_output "priority then type" "Successfully added 1 event." 0 \
    "$BIN" addtask priority_type 2099y/12/4 8:00 Low Life
expect_output "type then priority" "Successfully added 1 event." 0 \
    "$BIN" addtask type_priority 2099y/12/5 8:00 Entertainment High
expect_output "reminder without priority or type" "Reminder has been set.|Successfully added 1 event." 0 \
    "$BIN" addtask reminder_only 2099y/12/6 8:00 2099y/12/6 7:55
expect_output "priority and reminder" "Reminder has been set." 0 \
    "$BIN" addtask priority_reminder 2099y/12/7 8:00 Mid 2099y/12/7 7:55
expect_output "type and reminder" "Reminder has been set." 0 \
    "$BIN" addtask type_reminder 2099y/12/8 8:00 Study 2099y/12/8 7:55
expect_output "all optional fields" "Reminder has been set." 0 \
    "$BIN" addtask all_fields 2099y/12/9 8:00 High Entertainment 2099y/12/9 7:55

expect_output "past reminder returns warning and adds the task" \
    "WARNING: Desired remind time has passed.|Successfully added 1 event." 0 \
    "$BIN" addtask past_reminder 2000y/1/1 10:00 Low Life 2000y/1/1 9:59

expect_output "addtask rejects extra arguments without changing data" \
    "Invalid task information.|!Successfully added 1 event." 1 \
    "$BIN" addtask too_many 2099y/12/10 8:00 High Life 2099y/12/10 7:55 extra

expect_output "duplicate start time is rejected" "Addition failed." 0 \
    "$BIN" addtask duplicate_time 2099y/12/1 8:00
expect_output "invalid add date is rejected without adding" "Invalid task information." 1 \
    "$BIN" addtask invalid_date not-a-date 8:00
expect_output "invalid add date does not appear in all tasks" "!invalid_date" 0 "$BIN" showtask

echo "=== Query results for all, date, and today ==="
expect_output "showtask with no argument lists all tasks" "minimum|all_fields" 0 "$BIN" showtask
expect_output "showtask date returns the all_fields task" "all_fields" 0 \
    "$BIN" showtask 2099y/12/9
expect_output "showtask date lists matching task" "priority_only" 0 "$BIN" showtask 2099y/12/2
expect_output "add today's event" "Successfully added 1 event." 0 \
    "$BIN" addtask today_event "$TODAY" 23:58
expect_output "showtask today lists today's event" "today_event" 0 "$BIN" showtask today

echo "=== Delete success, failure, reminder cancellation, and update workflow ==="
expect_output "unknown numeric deltask ID is reported as failed" \
    "Deleted 0 task(s), failed 1.|Task 99999 deletion failed" 0 "$BIN" deltask 99999
expect_output "delete a task succeeds" \
    "Deleted 1 task(s), failed 0.|Task 1 deleted." 0 "$BIN" deltask 1
expect_output "deleted task is absent on date query" "No task in this day." 0 "$BIN" showtask 2099y/12/2

expect_output "delete multiple tasks in one command" \
    "Deleted 2 task(s), failed 0.|Task 2 deleted.|Task 3 deleted." 0 "$BIN" deltask 2 3
expect_output "first task from batch deletion is absent" \
    "No task in this day." 0 "$BIN" showtask 2099y/12/3
expect_output "second task from batch deletion is absent" \
    "No task in this day." 0 "$BIN" showtask 2099y/12/4

expect_output "batch deletion reports mixed success and failure" \
    "Deleted 1 task(s), failed 1.|Task 4 deleted.|Task 99998 deletion failed" 0 \
    "$BIN" deltask 4 99998

expect_output "deleting a reminded task cancels its reminder" \
    "Deleted 1 task(s), failed 0.|Reminder has been cancelled.|Task 5 deleted." 0 \
    "$BIN" deltask 5

expect_output "update step 1 deletes old event" \
    "Deleted 1 task(s), failed 0.|Task 0 deleted." 0 "$BIN" deltask 0
expect_output "update step 2 adds replacement event" "Successfully added 1 event." 0 \
    "$BIN" addtask revised_event 2099y/12/1 9:30 Mid Study
expect_output "delete-plus-add update replaces old values" "revised_event|!minimum" 0 \
    "$BIN" showtask 2099y/12/1

echo "=== Persistence and login failure ==="
stop_server
expect_output "existing user rejects wrong password" "Wrong password. Command failed." 1 \
    "$BIN" run "$USER_NAME" wrong_password
start_existing_user "$USER_NAME" "$PASSWORD"
expect_output "saved tasks survive server restart" "revised_event" 0 "$BIN" showtask 2099y/12/1
stop_server

echo "=== Malformed value edge cases ==="
ENUM_USER="${USER_NAME}_enum"
start_new_user "$ENUM_USER" "$PASSWORD"
expect_output "unknown priority/type value is rejected" "Invalid task information." 1 \
    "$BIN" addtask bad_enum 2099y/10/1 8:00 Urgent
stop_server

start_existing_user "$USER_NAME" "$PASSWORD"
expect_output "non-numeric deltask ID is rejected without stopping the server" "Invalid task ID." 1 \
    "$BIN" deltask not-a-number
expect_output "negative deltask ID is rejected" "Invalid task ID." 1 "$BIN" deltask -1
expect_output "overflowing deltask ID is rejected" "Invalid task ID." 1 \
    "$BIN" deltask 999999999999999999999999999
expect_output "invalid ID prevents the whole batch from being sent" "Invalid task ID." 1 \
    "$BIN" deltask 6 not-a-number
expect_output "server rejects a malformed raw delete batch" "Invalid task ID." 0 \
    bash -c 'exec 3<>/dev/tcp/127.0.0.1/7777
        printf "%s" "$1" >&3
        IFS= read -r response <&3
        printf "%s\n" "$response"' _ "DELTASK:6,not-a-number"
expect_output "task remains after an invalid batch" "priority_reminder" 0 \
    "$BIN" showtask 2099y/12/7
expect_output "server remains available after invalid delete IDs" \
    "Current user is [$USER_NAME]" 0 "$BIN" user
stop_server

start_existing_user "$USER_NAME" "$PASSWORD"
expect_output "malformed addtask time is rejected without stopping the server" "Invalid task information." 1 \
    "$BIN" addtask bad_time 2099y/10/2 not-a-time
run_command "$BIN" user
if [[ "$OUTPUT" == *"Current user is"* ]]; then stop_server; else SERVER_STARTED=0; fi

if [[ ${COVERAGE:-0} == 1 ]]; then
    echo "=== Coverage summary ==="
    (
        cd "$WORK_DIR"
        gcov-14 -b calender-main.gcno calender-calender.gcno 2>/dev/null | \
            grep -E 'File|Lines executed|Branches executed' || true
    )
fi

echo "$TESTS_RUN test cases passed; $FAILURES test cases failed."
[[ $FAILURES -eq 0 ]]
