# Labo ↔ SIEM (brouillon)

Ce que le labo fournit au SIEM, et où le SIEM le trouve.

## Réseau

Réseau Docker `siem-purple-lab`, créé par `make lab-shared` avec `--internal`
(aucun accès à Internet). Toutes les cibles et l'attaquant y sont branchés.

Le SIEM n'est PAS branché sur ce réseau pour la détection : sur un bridge
Docker standard, un troisième conteneur ne voit jamais le trafic unicast
entre deux autres conteneurs (seul le broadcast/multicast est répété à tous
les ports, comportement normal d'un switch). Voir « Capteurs réseau »
ci-dessous pour comment le SIEM observe quand même les sondages de ports.

## Capteurs réseau (`lab/sensor/`)

Chaque cible exposée au réseau (`cible-ssh`, `cible-web`) a un conteneur
capteur à côté, qui partage son espace réseau (`network_mode:
service:<cible>` ou équivalent `--network container:<cible>`) : il voit donc
exactement le trafic entrant de la cible, sans mode promiscuous ni accès
privilégié à l'hôte. Il lance deux `tcpdump`, qui écrivent dans le même
fichier du volume partagé :

```
tcpdump -i eth0 -n -l -tt -Q in  'tcp[tcpflags] & (tcp-syn|tcp-ack) == tcp-syn'
tcpdump -i eth0 -n -l -tt -Q out 'tcp[tcpflags] & tcp-push != 0'
```

- Le premier (`-Q in`, inchangé) : un SYN reçu par la cible, un sondage de
  port. Une ligne par sondage, par exemple :

  ```
  1794065993.824869 IP 172.20.0.3.32871 > 172.20.0.2.22: Flags [S], seq 3156363128, win 64240, length 0
  ```

  Champs utiles au SIEM : l'horodatage en tête (epoch,
  secondes.microsecondes), l'IP et le port source (avant `>`), l'IP et le
  port destination (après `>`, avant `:`).

- Le second (`-Q out`) : la cible répond avec des données. Un scan de ports
  simple (SYN scan, `nmap -sS`) ne termine jamais la connexion (il renvoie
  un RST sans jamais accuser réception du SYN-ACK) ; un scan de version
  (`nmap -sV`) la termine pour de vrai afin d'interroger le service, et la
  cible lui répond alors avec des données. C'est ce deuxième capteur qui
  rend ça visible, et qui distingue un scan de version d'un simple scan de
  ports avec la télémétrie réseau. Une ligne par paquet sortant avec
  données, par exemple :

  ```
  1794065994.120000 IP 172.20.0.2.22 > 172.20.0.3.32871: Flags [P.], seq 1:22, ack 1, win 65535, length 21
  ```

  Champs utiles : la source (avant `>`) est toujours la cible elle-même
  (service qui répond), la destination (après `>`, avant `:`) le pair
  distant (l'éventuel scanneur).

## Logs des cibles

Volume Docker `siem-purple-lab-logs`, créé par `make lab-shared`. Les cibles
et leurs capteurs y écrivent, le SIEM le lit en lecture seule sous
`/var/log/lab/` :

| Cible | Fichier vu par le SIEM | Format |
|---|---|---|
| `cible-ssh` | `/var/log/lab/ssh/auth.log` | syslog standard de sshd |
| `cible-ssh` (capteur) | `/var/log/lab/net/cible-ssh.log` | sortie texte de tcpdump (voir ci-dessus) |
| `cible-web` | `/var/log/lab/web/access.log` | format `lab_combined` de nginx (ci-dessous) |
| `cible-web` (capteur) | `/var/log/lab/net/cible-web.log` | sortie texte de tcpdump (voir ci-dessus) |
| `cible-poste` | `/var/log/lab/poste/agent.jsonl` | JSON Lines, un événement par ligne (voir ci-dessous) |

### Format `lab_combined` (`access.log`)

Format `combined` standard de nginx, étendu de deux champs ajoutés par
l'équipe (format `log_format` défini dans chaque config nginx du labo :
`lab/adapter/default.conf.template`, `lab/bank/web_dir_listing/default.conf`,
`lab/bank/web_verbose_errors/default.conf`) :

```
$remote_addr - $remote_user [$time_local] [$msec] "$request" $status $body_bytes_sent "$http_referer" "$http_user_agent" "$request_body"
```

- `[$msec]` : horodatage epoch en secondes avec décimales (`1762541935.823`),
  ajouté car `$time_local` seul n'a qu'une résolution d'une seconde (trop
  imprécis pour le scoreur sur une attaque web très rapide). C'est ce champ
  que le parser utilise, `$time_local` reste pour la lecture humaine.
- `"$request_body"` : corps brut de la requête (vide pour un GET), ajouté
  car le format `combined` standard ne logue jamais le corps d'un POST,
  rendant invisibles les attaques dont la charge utile y est (`sqli_login`,
  `xss_stored`, `xxe`, `file_upload_webshell`, `default_login`). Échappé par
  nginx comme n'importe quel champ (guillemets et caractères de contrôle en
  `\xHH`), jamais tronqué côté nginx : `client_max_body_size` du labo borne
  déjà la taille max, et le parser tronque lui-même à `EVENT_FIELD_MAX`.

### Télémétrie de `cible-poste` (`agent.jsonl`)

Une ligne JSON par événement. Champs communs à tous : `type`, `timestamp_ms`
(epoch ms UTC), `host`.

- `new_process` : `pid`, `ppid`, `user`, `exe`, `cmdline`.
- `outbound_conn` : `pid`, `proc`, `dest_ip`, `dest_port`, `proto`.

Exemples et scénarios producteurs : `lab/bank/poste_default/README.md`. Ce
format est stable : la piste `auditd` a été écartée (incompatible avec
l'isolation des conteneurs du labo, voir `lab/bank/poste_default/README.md`),
et le format ne change pas. La source, elle, a changé : le sondage seul
ratait la plupart des commandes courtes (plus rapides que l'intervalle de
sondage) ; un hook d'exec (`exec_hook.c`, chargé par `/etc/ld.so.preload`
dans chaque processus du poste) signale maintenant chaque exécution dès
qu'elle a lieu, sans attendre le sondage suivant. Le sondage reste le filet
de secours (binaires statiques, connexions sortantes).

## Vérité terrain

Les scénarios écrivent dans `lab/runs/<date>/ground-truth.jsonl` sur l'hôte
(format : `ground-truth.md`). Le SIEM le voit sous `/var/lib/siem/runs/`, en
lecture seule, et seul le scoreur le lit.
