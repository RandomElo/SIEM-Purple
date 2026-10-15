#!/bin/sh
# Send sshd's authpriv logs to the shared path the SIEM reads, then run sshd.
set -e
ssh-keygen -A
mkdir -p /run/sshd /var/log/lab/ssh
echo 'auth,authpriv.*  -/var/log/lab/ssh/auth.log' > /etc/rsyslog.d/00-lab.conf
rsyslogd
exec /usr/sbin/sshd -D
