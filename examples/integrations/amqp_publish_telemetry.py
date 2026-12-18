#!/usr/bin/env python3
"""
Publish one telemetry JSON to an on-prem Autoconnecto AMQP broker.

Public cloud does not expose AMQP. Use MQTT/HTTPS/CoAPS on the internet.
On a private install: exchange autoconnecto (topic), routing key
devices.<device-token>.telemetry — same JSON body as MQTT.

  pip install pika
  export AMQP_URL='amqp://user:pass@broker-host:5672/%2F'
  export DEVICE_TOKEN='your-device-token'
  python amqp_publish_telemetry.py

Do not commit real credentials.
"""

from __future__ import annotations

import json
import os
import sys
import time

try:
    import pika
except ImportError:
    print("Install pika: pip install pika", file=sys.stderr)
    sys.exit(1)


def main() -> int:
    url = os.environ.get("AMQP_URL", "").strip()
    token = os.environ.get("DEVICE_TOKEN", "").strip()
    if not url or not token:
        print("Set AMQP_URL and DEVICE_TOKEN", file=sys.stderr)
        return 2

    body = {
        "temperature": 24.5,
        "humidity": 55,
        "ts": int(time.time() * 1000),
    }
    routing_key = f"devices.{token}.telemetry"
    params = pika.URLParameters(url)
    connection = pika.BlockingConnection(params)
    channel = connection.channel()
    channel.basic_publish(
        exchange="autoconnecto",
        routing_key=routing_key,
        body=json.dumps(body).encode("utf-8"),
        properties=pika.BasicProperties(
            content_type="application/json",
            delivery_mode=2,
        ),
    )
    connection.close()
    print(f"published exchange=autoconnecto routing_key={routing_key}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
