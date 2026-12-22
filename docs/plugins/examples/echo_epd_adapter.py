#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reference ZelyraChess zelyra-plugin/v1 SDK adapter example.

Demonstrates:
- Handshake with mandatory SPDX license & explicit capabilities
- Bounded JSON-line stdio RPC with zero shell/network side effects
- EPD export formatting and deterministic error handling
"""

import json
import sys

PROTOCOL = "zelyra-plugin/v1"


def respond(ok: bool, payload=None, error_code="", error_message=""):
    msg = {"protocol": PROTOCOL, "ok": ok}
    if ok:
        msg["payload"] = payload or {}
    else:
        msg["errorCode"] = error_code
        msg["errorMessage"] = error_message
    sys.stdout.write(json.dumps(msg, separators=(",", ":")) + "\n")
    sys.stdout.flush()


def main() -> int:
    for raw_line in sys.stdin:
        line = raw_line.strip()
        if not line:
            continue
        try:
            req = json.loads(line)
        except Exception as exc:
            respond(False, error_code="invalid_json", error_message=str(exc))
            continue

        if req.get("protocol") != PROTOCOL:
            respond(False, error_code="protocol_mismatch", error_message="Expected zelyra-plugin/v1")
            continue

        method = req.get("method", "")
        if method == "handshake":
            respond(True, {
                "protocol": PROTOCOL,
                "id": "eu.zelyra.sdk.echo-epd-adapter",
                "name": "ZelyraChess SDK Reference EPD Adapter",
                "version": "1.0.0",
                "license": "GPL-3.0-or-later",
                "capabilities": ["data_source", "epd_export"],
            })
        elif method == "shutdown":
            respond(True, {"bye": True})
            return 0
        elif method == "export_epd":
            params = req.get("params") or {}
            fen = str(params.get("fen", "")).strip()
            record_id = str(params.get("id", "pos-1")).replace('"', "").strip()
            parts = fen.split()
            if len(parts) < 4:
                respond(False, error_code="invalid_fen", error_message="FEN must have at least 4 fields")
                continue
            epd = f"{parts[0]} {parts[1]} {parts[2]} {parts[3]} id \"{record_id}\";"
            respond(True, {"epd": epd, "formatVersion": "epd/1.0"})
        elif method == "simulate_crash":
            sys.exit(42)
        else:
            respond(False, error_code="unknown_method", error_message=f"Unsupported method: {method}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
