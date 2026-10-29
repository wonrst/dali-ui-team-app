#!/usr/bin/env python3
"""Run the same simulator with an explicit, recorded SDK/font test environment."""
import json
import os
from pathlib import Path
import sys

if len(sys.argv) < 2:
    raise SystemExit('Usage: tools/run-profile.py environment.json [simulator arguments]')
profile = json.loads(Path(sys.argv[1]).read_text())
if not isinstance(profile, dict) or any(not isinstance(k, str) or not isinstance(v, str) for k, v in profile.items()):
    raise SystemExit('The profile must map environment variable names to strings.')
environment = dict(os.environ, **profile)
if 'LD_LIBRARY_PATH' in profile:
    environment['TEAM_LANGUAGE_RUNTIME_PATH'] = profile['LD_LIBRARY_PATH']
script = Path(__file__).resolve().with_name('run-simulator.sh')
os.execve(script, [str(script), *sys.argv[2:]], environment)
