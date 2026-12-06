#!/usr/bin/env bash
# Run from the matched motor-test bundle on the Zybo; do not use PATH binaries.
set -euo pipefail
bundle_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [[ $EUID -ne 0 ]]; then
    echo "Run: sudo $0" >&2
    exit 2
fi
if pgrep -x dmotord >/dev/null; then
    echo 'An existing dmotord is running. Quit its maintenance client with q, then stop that daemon before launching this bundle.' >&2
    exit 2
fi
cd "$bundle_dir"
sha256sum -c SHA256SUMS
log_file=$(mktemp /tmp/dmotor-motor-test.XXXXXX.log)
echo "Motor 0: 249 counts/rev, duty -100..100%, 30-second pulses. Log: $log_file"
./dmotord --powered-commissioning /dev/dmotor0 "$bundle_dir/motor0.conf" --direct-duty 100 0 >"$log_file" 2>&1 &
daemon_pid=$!
cleanup() {
    kill -INT "$daemon_pid" 2>/dev/null || true
    wait "$daemon_pid" 2>/dev/null || true
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ready=false
for ((attempt=0; attempt<100; attempt++)); do
    if ! kill -0 "$daemon_pid" 2>/dev/null; then
        cat "$log_file" >&2
        exit 1
    fi
    if grep -q 'POWERED commissioning service ready' "$log_file"; then
        ready=true
        break
    fi
    sleep 0.05
done
if [[ $ready != true ]]; then
    echo "Daemon did not become ready; see $log_file" >&2
    tail -n 20 "$log_file" >&2
    exit 1
fi
if ! grep -q 'limit_q16=65536 floor_q16=0 pulse_us=30000000' "$log_file"; then
    echo 'Unexpected daemon limits; refusing to start maintenance.' >&2
    cat "$log_file" >&2
    exit 1
fi
./dmotor-maint
