# Target: SSH server with password auth and a weak account.
# DELIBERATELY insecure, for the isolated lab only. Passwords are fake.
FROM debian:12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends openssh-server rsyslog \
 && rm -rf /var/lib/apt/lists/*

# Test-only accounts (documented as fake in machine.json).
RUN useradd -m -s /bin/bash admin \
 && echo 'admin:admin123' | chpasswd \
 && echo 'root:toor' | chpasswd

# Misconfigurations: password + root login, no attempt throttling. MaxStartups
# is raised and the PAM failure delay removed (nodelay), so the box accepts a
# flood of login attempts and rejects each at once, with no rate limiting.
RUN sed -i 's/^#*PasswordAuthentication.*/PasswordAuthentication yes/' /etc/ssh/sshd_config \
 && sed -i 's/^#*PermitRootLogin.*/PermitRootLogin yes/' /etc/ssh/sshd_config \
 && printf '\nMaxStartups 200:100:400\n' >> /etc/ssh/sshd_config \
 && sed -i 's/\(pam_unix\.so.*\)/\1 nodelay/' /etc/pam.d/common-auth

COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

EXPOSE 22
CMD ["/entrypoint.sh"]
