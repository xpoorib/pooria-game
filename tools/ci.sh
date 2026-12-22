#!/usr/bin/env bash
# ci.sh TITLE COMMAND...: runs a command; when it fails, the end of its output
# also becomes an annotation, so that the reason is visible without the log.
title="$1"; shift
log="$(mktemp)"
"$@" 2>&1 | tee "$log"
rc="${PIPESTATUS[0]}"
if [ "$rc" -ne 0 ]; then
  text="$(grep -vE '^\[[0-9]+/[0-9]+\] (Building|Linking|Generating)' "$log" | tail -n 60 | cut -c1-400)"
  text="${text//'%'/'%25'}"; text="${text//$'\r'/}"; text="${text//$'\n'/'%0A'}"
  echo "::error title=${title} failed (exit ${rc})::${text}"
fi
rm -f "$log"
exit "$rc"
