#!/bin/sh
# Send sshd's authpriv logs to the shared path the SIEM reads, then run sshd.
set -e
ssh-keygen -A
mkdir -p /run/sshd /var/log/lab/ssh
# rsyslog defaults new files to root:adm, mode 0640: unreadable by the SIEM
# container (a different, non-adm user). Force 0644 so it can tail it.
printf '$FileCreateMode 0644\nauth,authpriv.*  -/var/log/lab/ssh/auth.log\n' \
  > /etc/rsyslog.d/00-lab.conf
rsyslogd
exec /usr/sbin/sshd -D
