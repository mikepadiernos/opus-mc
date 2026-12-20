#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Configures the local test site, adds its newsgroups, and runs innd in the
# foreground. innd hands reader connections to nnrpd.
set -eu

conf=/etc/news/inn.conf
sed -i \
	-e 's/^pathhost:.*/pathhost:                    news.opus.test/' \
	-e 's/^organization:.*/organization:                "Opus MC local test server"/' \
	"$conf"
grep -q '^domain:' "$conf" || printf 'domain:                      opus.test\n' >>"$conf"

add_group() {
	group=$1
	description=$2
	if ! grep -q "^$group " /var/lib/news/active; then
		printf '%s 0000000000 0000000001 y\n' "$group" >>/var/lib/news/active
		printf '%s\t%s\n' "$group" "$description" >>/var/lib/news/newsgroups
	fi
}

add_group opus.test.general "Opus MC test discussion (synthetic)"
add_group opus.test.announce "Opus MC test announcements (synthetic)"
chown news:news /var/lib/news/active /var/lib/news/newsgroups

exec su news -s /bin/sh -c 'exec /usr/lib/news/bin/innd -f'
