#!/bin/sh
# Create the shared log dir at runtime (the volume hides the image one), before
# nginx opens its access_log there.
mkdir -p /var/log/lab/web
