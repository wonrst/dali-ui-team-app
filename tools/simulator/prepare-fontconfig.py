#!/usr/bin/env python3
"""Add process-local Product weight aliases without changing the base fixture."""
import os
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

build = Path(sys.argv[1]).resolve()
build.mkdir(parents=True, exist_ok=True)
base = Path(os.environ.get('FONTCONFIG_FILE', '/etc/fonts/fonts.conf')).resolve()
output = build / 'fontconfig.conf'
# A nested run may already use our wrapper.
if base != output:
    if not base.is_file():
        raise SystemExit(f'FontConfig base is missing: {base}')
    config = ET.Element('fontconfig')
    ET.SubElement(config, 'include').text = str(base)
    ET.SubElement(config, 'include').text = str(Path(__file__).with_name('product-aliases.conf').resolve())
    output.write_text('<?xml version="1.0"?>\n<!DOCTYPE fontconfig SYSTEM "fonts.dtd">\n' + ET.tostring(config, encoding='unicode') + '\n')

env = dict(os.environ, FONTCONFIG_FILE=str(output))
for alias, weight in [('Regular', 80), ('Medium', 100), ('SemiBold', 180), ('Bold', 200)]:
    actual = subprocess.check_output(['fc-match', '-f', '%{family}|%{weight}', 'Product ' + alias], env=env, text=True)
    family, actual_weight = actual.split('|')
    if 'Noto Sans' not in family.split(',') or int(actual_weight) != weight:
        raise SystemExit(f'Product {alias} needs the corresponding Noto Sans face; got {actual}. Set FONTCONFIG_FILE to the local product fixture.')
print(output)
