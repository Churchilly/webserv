#!/usr/bin/env python3
import os
print("Content-type: text/plain\n")
print("visit count:", os.environ.get("VISIT_COUNT", "<none>"))
