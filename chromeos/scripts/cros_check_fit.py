#!/usr/bin/env python3
# Copyright 2025 The ChromiumOS Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""Checks all configurations in a FIT image by applying DT overlays."""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import libfdt


def try_apply_overlay(dtb_file, dtbo_files, temp_dir):
    """Try applying overlays to a base DTB using fdtoverlay."""
    if not dtbo_files:
        return True

    output_dtb = os.path.join(temp_dir, "out.dtb")
    cmd = ["fdtoverlay", "-o", output_dtb, "-i", str(dtb_file)]
    cmd += [str(x) for x in dtbo_files]
    print(f"Running: {' '.join(cmd)}")

    result = subprocess.run(
        cmd,
        capture_output=True,
        text=True,
    )
    if result.returncode == 0:
        return True

    if result.stdout:
        print(f"  fdtoverlay stdout:\n{result.stdout}")
    if result.stderr:
        print(f"  fdtoverlay stderr:\n{result.stderr}")
    return False


def get_subnode_offsets(fit, parent_offset):
    """Yields the offsets of all subnodes of a given parent node."""
    subnode_offset = fit.first_subnode(parent_offset)
    while subnode_offset >= 0:
        yield subnode_offset
        try:
            subnode_offset = fit.next_subnode(subnode_offset)
        except libfdt.FdtException:
            break


def get_node_properties(fit, node_offset):
    properties = {}
    prop_offset = fit.first_property_offset(node_offset)
    while True:
        prop = fit.get_property_by_offset(prop_offset)
        properties[prop.name] = prop
        try:
            prop_offset = fit.next_property_offset(prop_offset)
        except libfdt.FdtException:
            break
    return properties


def _check_fit(fit_image, temp_dir):
    with open(fit_image, "rb") as f:
        fit_data = f.read()

    fit = libfdt.Fdt(fit_data)

    image_paths = {}
    images_node = fit.path_offset("/images")

    for image_node_offset in get_subnode_offsets(fit, images_node):
        image_name = fit.get_name(image_node_offset)
        properties = get_node_properties(fit, image_node_offset)
        image_type = properties["type"].decode("ascii").strip("\x00")
        if image_type != "flat_dt":
            continue
        image_compress = properties["compression"].decode("ascii").strip("\x00")
        if image_compress != "lz4":
            raise ValueError(f"Unsupported image compression {image_compress}")
        image_data = properties["data"]
        image_file = properties["description"].as_str()
        image_path = temp_dir / image_file
        image_compress_path = temp_dir / (image_file + ".lz4")
        print(f"Writing to {image_path}")
        with open(image_compress_path, "wb") as f:
            f.write(image_data)
        subprocess.check_call(["lz4", "-d", str(image_compress_path)])
        if not image_path.is_file():
            raise ValueError(f"Failed to decompress as {image_path}")
        image_paths[image_name] = image_path

    try:
        configs_node = fit.path_offset("/configurations")
    except libfdt.FdtException:
        print("No '/configurations' node found in the FIT image.")
        return 0

    config_offsets = list(get_subnode_offsets(fit, configs_node))

    if not config_offsets:
        print("No configurations found in the FIT image.")
        return 0

    all_configs_ok = True
    for config_node_offset in config_offsets:
        config_name = fit.get_name(config_node_offset)
        if not config_name:
            print(f"Error: Could not get name for configuration at offset {config_node_offset}", file=sys.stderr)
            all_configs_ok = False
            continue
        print(f"Checking configuration: {config_name}")

        properties = get_node_properties(fit, config_node_offset)

        dtb_list = properties["fdt"].decode("ascii").split("\x00")
        dtb_list.pop()  # Drop trailing ""

        dtb = image_paths[dtb_list[0]]
        dtbos = [image_paths[x] for x in dtb_list[1:]]

        if not try_apply_overlay(dtb, dtbos, temp_dir):
            all_configs_ok = False
            continue

        print(f"  Configuration '{config_name}' OK")

    if not all_configs_ok:
        print("\nSome configurations failed the check.", file=sys.stderr)
        return 1

    print("\nAll configurations checked successfully.")
    return 0


def main(argv):
    """Main function."""
    parser = argparse.ArgumentParser(
        description="Checks all configurations in a FIT image by applying DT overlays."
    )
    parser.add_argument("fit_image", help="Path to the FIT image (vmlinuz)")
    opts = parser.parse_args(argv)

    with tempfile.TemporaryDirectory() as temp_dir:
        temp_dir = tempfile.mkdtemp()
        temp_dir = Path(temp_dir)
        _check_fit(opts.fit_image, temp_dir)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))