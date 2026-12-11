#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The release files agree: install/SHA256SUMS lists every package of install/ and install/older/ and matches them, and the
# package the site, the launchers and the READMEs install (install/gabare-*.fwsc, the newest SHA256SUMS names) is the only
# one in install/. Gabare has no package at the top of the repository.   sh source/tests/release_check.sh
cd "$(dirname "$0")/../.." || exit 1
fail=0
( cd install && sha256sum -c SHA256SUMS >/dev/null 2>&1 ) || { echo "FAIL  install/SHA256SUMS does not match the files"; fail=1; }
for f in install/gabare-*.fwsc install/older/gabare-*.fwsc; do
    [ -f "$f" ] || continue
    grep -q "^[0-9a-f]\{64\}  ${f#install/}\$" install/SHA256SUMS || { echo "FAIL  $f is not in install/SHA256SUMS"; fail=1; }
done
set -- install/gabare-*.fwsc
[ -f "$1" ] || { echo "FAIL  no install/gabare-*.fwsc"; exit 1; }
# the launchers take the last install/gabare-*.fwsc by name (0.9 sorts after 0.15): only one may be there
if [ $# = 1 ]; then echo "ok    $1 is the only package in install/"
else echo "FAIL  $# packages in install/ ($*): move the older ones to install/older/"; fail=1; fi
newest=$(ls install/gabare-*.fwsc | sort -V | tail -n 1)
# what the web installer takes: the newest gabare-X.Y.fwsc that SHA256SUMS names outside older/ (webinstall.js newestInSums)
named=$(sed -n 's/^[0-9a-f]\{64\}  \(gabare-[0-9.]*[0-9]\.fwsc\)$/\1/p' install/SHA256SUMS | sort -V | tail -n 1)
if [ "install/$named" = "$newest" ]; then echo "ok    install/SHA256SUMS names $named, the newest in install/"
else echo "FAIL  install/SHA256SUMS names '$named' as the newest, install/ has $newest"; fail=1; fi
for f in *.fwsc; do
    [ -f "$f" ] && { echo "FAIL  $f at the top of the repository: Gabare's packages are in install/"; fail=1; }
done
[ $fail = 0 ] && echo "release_check: passed"
exit $fail
