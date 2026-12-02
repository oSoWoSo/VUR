#!/usr/bin/env python3
"""Serialize the distribution flags as GN lists without shell re-quoting."""
import json
import shlex
import sys

flags = {
    "extra_cflags": shlex.split(sys.argv[1]) + ["-Wno-psabi"],
    "extra_cflags_c": shlex.split(sys.argv[2]),
    "extra_cflags_cc": shlex.split(sys.argv[3]) + ["-DSKCMS_DLL", "-USK_HIDE_PATH_EDIT_METHODS"],
    "extra_ldflags": shlex.split(sys.argv[4]),
}
for name, values in flags.items():
    print(name + "=" + json.dumps(values).replace("$", "\\$"))
