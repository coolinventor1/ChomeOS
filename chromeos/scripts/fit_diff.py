#!/usr/bin/env python3
# Copyright 2025 The ChromiumOS Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""Checks the diff between two FIT images."""

import argparse
import dataclasses
import enum
from pathlib import Path
import subprocess
import sys
import tempfile

import libfdt

import dtb_diff


class Fit(dtb_diff.Dtb):
    PATH_CONFIGURATIONS = "/configurations"
    PATH_IMAGES = "/images"

    def __init__(self, data, temp_dir):
        super().__init__(data)
        self.temp_dir = temp_dir
        self.image_paths = {}

    @classmethod
    def property_to_ascii(cls, prop):
        return prop.decode("ascii").strip("\x00")

    @classmethod
    def property_to_ascii_list(cls, prop):
        return cls.property_to_ascii(prop).split("\x00")

    def get_config_node_offsets(self):
        configs_offset = self.path_offset(self.PATH_CONFIGURATIONS)
        for offset in self.get_subnode_offsets(configs_offset):
            yield offset

    def get_sku_compatibles(self):
        compatibles = {}
        for offset in self.get_config_node_offsets():
            name = self.get_name(offset)
            properties = self.get_node_properties(offset)
            for compat in self.property_to_ascii_list(properties["compatible"]):
                if "-sku" not in compat:
                    continue
                compatibles[compat] = (offset, name)
        return compatibles

    def _save_image_to_file(self, image_name):
        image_path = self.image_paths.get(image_name)
        if image_path:
            return image_path

        path = f"{self.PATH_IMAGES}/{image_name}"
        offset = self.path_offset(path)
        properties = self.get_node_properties(offset)
        compression = self.property_to_ascii(properties["compression"])
        if compression != "lz4":
            raise ValueError(f"Unsupported image compression {compression}")

        image_data = properties["data"]
        image_file = properties["description"].as_str()
        image_path = self.temp_dir / image_file
        image_compressed_path = self.temp_dir / (image_file + ".lz4")

        with open(image_compressed_path, "wb") as f:
            f.write(image_data)
        subprocess.check_call(["lz4", "-d", "-q", str(image_compressed_path)])
        if not image_path.is_file():
            raise ValueError(f"Failed to decompress as {image_path}")
        self.image_paths[image_name] = image_path
        return image_path

    def _try_apply_overlay(self, dtb_file, dtbo_files, output_dtb):
        cmd = ["fdtoverlay", "-o", str(output_dtb), "-i", str(dtb_file)]
        cmd += [str(x) for x in dtbo_files]
        #print(f"Running: {' '.join(cmd)}")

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

    def apply_overlay(self, config_node_offset):
        name = self.get_name(config_node_offset)
        properties = self.get_node_properties(config_node_offset)
        dtb_list = self.property_to_ascii_list(properties["fdt"])
        dtb_files = []
        for dtb in dtb_list:
            dtb_files.append(self._save_image_to_file(dtb))
        dtb_file = dtb_files[0]
        dtbo_files = dtb_files[1:]
        if not dtbo_files:
            return dtb_file
        output_dtb = self.temp_dir / f"{name}.dtb"
        if not self._try_apply_overlay(dtb_file, dtbo_files, output_dtb):
            raise ValueError(f"Failed to apply overlay for {name}")
        return output_dtb

    def has_overlay(self, config_node_offset):
        properties = self.get_node_properties(config_node_offset)
        dtb_list = self.property_to_ascii_list(properties["fdt"])
        return len(dtb_list) > 1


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
        image_compressed_path = temp_dir / (image_file + ".lz4")
        print(f"Writing to {image_path}")
        with open(image_compressed_path, "wb") as f:
            f.write(image_data)
        subprocess.check_call(["lz4", "-d", str(image_compressed_path)])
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
    parser.add_argument("fit_image0", help="Path to the 1st FIT image (vmlinuz)")
    parser.add_argument("fit_image1", help="Path to the 2nd FIT image (vmlinuz)")
    opts = parser.parse_args(argv)

    temp_dir0 = Path(tempfile.mkdtemp())
    temp_dir1 = Path(tempfile.mkdtemp())
    fit0 = Fit(dtb_diff.read_dtb(opts.fit_image0), temp_dir0)
    fit1 = Fit(dtb_diff.read_dtb(opts.fit_image1), temp_dir1)
    compatibles0 = fit0.get_sku_compatibles()
    compatibles1 = fit1.get_sku_compatibles()
    compatibles_only0 = {}
    compatibles_only1 = {}
    compared_pairs = set()
    for compat, (offset0, name0) in sorted(compatibles0.items()):
        value1 = compatibles1.get(compat)
        if value1 is None:
            compatibles_only0[compat] = (offset0, name0)
            continue
        offset1, name1 = value1
        pair = (name0, name1)
        if pair in compared_pairs:
            continue
        print(f"\nComparing FIT 0 {name0} with FIT 1 {name1} ({compat})")
        dtb_file0 = fit0.apply_overlay(offset0)
        dtb_file1 = fit1.apply_overlay(offset1)
        dtb0 = dtb_diff.read_dtb(dtb_file0)
        dtb1 = dtb_diff.read_dtb(dtb_file1)
        checker = dtb_diff.DtbDiffChecker()
        checker.check(dtb0, dtb1)
        compared_pairs.add(pair)
        compatibles1.pop(compat)
    for compat, (offset1, name1) in sorted(compatibles1.items()):
        compatibles_only1[compat] = (offset1, name1)

    # Check
    print("\n")
    for compat, (offset0, name0) in sorted(compatibles_only0.items()):
        print(f"compatible {compat} only in FIT 0 ({name0}, offset={offset0})")
    for compat, (offset1, name1) in sorted(compatibles_only1.items()):
        print(f"compatible {compat} only in FIT 1 ({name1}, offset={offset1})")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
