#!/bin/sh
set -eu
cd "$(dirname "$0")"
test -f src/chuck/src/core/chuck.h
printf '%s\n' 'miniAudicle uses the ChucK source included in Norris.'
