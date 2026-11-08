"""Static checks that the network sensors are wired to see their target's own
traffic (contracts/lab.md, "Capteurs réseau"), not sniffing the lab bridge.
"""

import re
import unittest

from tests.shimlib import LAB_DIR

COMPOSE = LAB_DIR / "docker-compose.yml"
ENTRYPOINT = LAB_DIR / "sensor" / "entrypoint.sh"
DOCKERFILE = LAB_DIR / "sensor" / "Dockerfile"


def service_block(text: str, name: str) -> str:
    match = re.search(rf"(?ms)^  {name}:\n(.*?)(?=^  \S|^\S|\Z)", text)
    if match is None:
        raise AssertionError(f"no {name} service in lab/docker-compose.yml")
    return match.group(1)


class TestSensorCompose(unittest.TestCase):
    def test_each_target_has_a_sensor_sharing_its_network(self):
        text = COMPOSE.read_text(encoding="utf-8")
        for target in ("ssh", "web"):
            block = service_block(text, f"capteur-{target}")
            self.assertIn(f'network_mode: "service:cible-{target}"', block, target)
            # No separate `networks:` with network_mode (compose refuses it).
            self.assertNotIn("networks:", block, target)
            self.assertIn(f"SENSOR_TARGET: cible-{target}", block, target)

    def test_sensors_only_get_net_raw(self):
        text = COMPOSE.read_text(encoding="utf-8")
        for target in ("ssh", "web"):
            block = service_block(text, f"capteur-{target}")
            self.assertIn("NET_RAW", block, target)
            self.assertNotIn("NET_ADMIN", block, target)
            self.assertNotIn("seccomp", block, target)


class TestSensorImage(unittest.TestCase):
    def test_entrypoint_filters_bare_syn_probes_only(self):
        entrypoint = ENTRYPOINT.read_text(encoding="utf-8")
        self.assertIn("tcpdump", entrypoint)
        self.assertIn("tcp[tcpflags] & (tcp-syn|tcp-ack) == tcp-syn", entrypoint)
        self.assertIn("-Q in", entrypoint)
        self.assertIn("SENSOR_TARGET", entrypoint)

    def test_entrypoint_also_captures_the_targets_own_data_pushes(self):
        # Un scan de version (nmap -sV) termine la connexion pour de vrai et
        # recoit des donnees de la cible, ce qu'un simple scan de ports ne
        # fait jamais (contracts/lab.md, parser_tcpdump_data.c) : un second
        # tcpdump, sortant uniquement, capture ce signal dans le meme fichier.
        entrypoint = ENTRYPOINT.read_text(encoding="utf-8")
        self.assertIn("tcp[tcpflags] & tcp-push != 0", entrypoint)
        self.assertIn("-Q out", entrypoint)

    def test_dockerfile_installs_tcpdump(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("tcpdump", dockerfile)


if __name__ == "__main__":
    unittest.main()
