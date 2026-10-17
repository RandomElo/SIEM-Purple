#!/usr/bin/env python3
"""Inspect the machine bank from the shell (used by deploy.sh).

``list``     print every machine in the bank, one per line.
``resolve``  print shell assignments for one machine, meant to be eval'd::

    eval "$(python3 bin/machine_cli.py resolve ssh_weak_password)"
    # -> MACHINE_NAME=ssh_weak_password
    #    MACHINE_SERVICE=cible-ssh
    #    MACHINE_CONTEXT=/abs/path/to/bank/ssh_weak_password
"""

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from lib.machine_bank import get_machine, load_bank  # noqa: E402

DEFAULT_BANK = Path(__file__).resolve().parent.parent / "bank"


def main(argv=None) -> int:
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--bank", type=Path, default=DEFAULT_BANK)

    parser = argparse.ArgumentParser(description=__doc__, parents=[common])
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("list", parents=[common])
    resolve = sub.add_parser("resolve", parents=[common])
    resolve.add_argument("name")
    args = parser.parse_args(argv)

    bank = load_bank(args.bank)

    if args.command == "list":
        for name in sorted(bank):
            print(f"{name}\t{bank[name].service}\t{bank[name].description}")
        return 0

    try:
        machine = get_machine(bank, args.name)
    except ValueError as error:
        print(f"machine_cli: {error}", file=sys.stderr)
        return 2

    context = (args.bank / machine.name).resolve()
    # Port the image serves on, for the log adapter to proxy to (see deploy.sh);
    # the first declared listening port, empty when the machine declares none.
    port = machine.listens[0].get("port", "") if machine.listens else ""
    # Space-separated KEY=VALUE pairs, eval'd by deploy.sh into -e flags. Lab
    # values are simple (no spaces/quotes), so no extra escaping is needed.
    def kv(mapping: dict) -> str:
        return " ".join(f"{k}={v}" for k, v in sorted((mapping or {}).items()))

    database = machine.database or {}
    print(f"MACHINE_NAME={machine.name}")
    print(f"MACHINE_SERVICE={machine.service}")
    print(f"MACHINE_CONTEXT={context}")
    print(f"MACHINE_IMAGE={machine.image or ''}")
    print(f"MACHINE_PORT={port}")
    print(f"MACHINE_ENV='{kv(machine.env)}'")
    print(f"MACHINE_DB_IMAGE={database.get('image', '')}")
    print(f"MACHINE_DB_ENV='{kv(database.get('env', {}))}'")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
