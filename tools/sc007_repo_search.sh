#!/usr/bin/env bash
# SC-007: search the working tree, build outputs and git history for the
# provisioned Wi-Fi password. Human-run: the password is read without echo and
# is never written to disk or shell history.
set -u

read -rsp "Wi-Fi password (not echoed): " P
printf '\n'

if [ -z "${P:-}" ]; then
    echo "P is empty - nothing checked" >&2
    exit 2
fi
trap 'unset P' EXIT

echo "== files containing the password (expect none) =="
grep -rIlF -- "$P" . build/ 2>/dev/null || true

echo "== git history match count (expect 0) =="
git log --all -p | grep -cF -- "$P" || true
