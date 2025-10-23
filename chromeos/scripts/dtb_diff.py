#!/usr/bin/env python3
# Copyright 2025 The ChromiumOS Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""Checks the diff between two DTBs."""

import dataclasses
import enum
import sys

import libfdt


class Dtb(libfdt.Fdt):
    """A class for working with a device tree blob.

    This class provides utility methods to access nodes, properties, and other
    information within a device tree blob.
    """

    def get_node_properties(self, node_offset):
        """Gets all properties of a given node.

        Args:
            node_offset: The offset of the node.

        Returns:
            A dict mapping property names to property objects.
        """
        try:
            prop_offset = self.first_property_offset(node_offset)
        except libfdt.FdtException:
            return {}

        properties = {}
        while True:
            prop = self.get_property_by_offset(prop_offset)
            properties[prop.name] = prop
            try:
                prop_offset = self.next_property_offset(prop_offset)
            except libfdt.FdtException:
                break
        return properties

    def get_subnode_offsets(self, parent_offset):
        """Yields the offsets of all subnodes of a given parent node.

        Args:
            parent_offset: The offset of the parent node.
        """
        try:
            subnode_offset = self.first_subnode(parent_offset)
        except libfdt.FdtException:
            return

        while True:
            yield subnode_offset
            try:
                subnode_offset = self.next_subnode(subnode_offset)
            except libfdt.FdtException:
                break

    def get_subnode_name_offsets(self, parent_offset):
        """Gets all subnodes of a given parent node.

        Args:
            parent_offset: The offset of the parent node.

        Returns:
            A dict mapping subnode names to their offsets.
        """
        offsets = {}
        for offset in self.get_subnode_offsets(parent_offset):
            name = self.get_name(offset)
            offsets[name] = offset
        return offsets

    def get_path(self, node_offset):
        """Gets the full path of a given node.

        Args:
            node_offset: The offset of the node.

        Returns:
            The full path of the node as a string.
        """
        path = []
        offset = node_offset
        while offset > 0:
            name = self.get_name(offset)
            path.append(name)
            offset = self.parent_offset(offset)
        path.append("")
        return "/".join(path[::-1])

    def node_path_by_phandle(self, phandle):
        """Gets the full path of a node with a given phandle.

        Args:
            phandle: The phandle of the node.

        Returns:
            The full path of the node as a string.
        """
        offset = self.node_offset_by_phandle(phandle)
        return self.get_path(offset)


class DtbDiffType(enum.Enum):
    """The type of a single diff between two DTBs."""

    PROPERTY_REMOVE = 0
    PROPERTY_ADD = 1
    PROPERTY_MODIFY = 2
    SUB_NODE_REMOVE = 3
    SUB_NODE_ADD = 4
    SUB_NODE_MODIFY = 5


@dataclasses.dataclass(frozen=True)
class DtbDiff:
    """A single diff between two DTBs (dtb0 and dtb1)."""

    node_path: str
    diff_type: DtbDiffType
    key: str
    value0: str = None
    value1: str = None


class DtbDiffChecker:
    """A class for checking the diff between two DTBs."""

    KEY_ALIASES = "aliases"
    KEY_PHANDLE = "phandle"
    KEY_SYMBOLS = "__symbols__"

    def __init__(self):
        """Initializes a DtbDiffChecker.

        Args:
            ignore_phandle_diff: Whether to ignore phandle differences.
        """
        self.ignore_aliases = True
        self.ignore_phandle_diff = True
        self.ignore_symbols = True
        self.dtb0 = None
        self.dtb1 = None
        self.phandle_map = {}

    @classmethod
    def _decode_phandle(cls, byte_data):
        """Decodes a phandle from a byte string.

        Args:
            byte_data: The byte string to decode.

        Returns:
            The decoded phandle as an integer.
        """
        return int.from_bytes(byte_data, byteorder="big")

    def _is_property_same(self, value0, value1):
        """Checks if two property values are the same.

        This function considers phandle mappings when comparing values.

        Args:
            value0: The first property value.
            value1: The second property value.

        Returns:
            True if the values are the same, False otherwise.
        """
        if value0 == value1:
            return True
        if len(value0) != len(value1):
            return False

        n = len(value0)
        if n % 4 != 0:
            return False

        for i in range(0, n, 4):
            slice0 = value0[i : i + 4]
            slice1 = value1[i : i + 4]
            if slice0 == slice1:
                continue
            phandle0 = self._decode_phandle(slice0)
            phandle1 = self._decode_phandle(slice1)
            if self.phandle_map.get(phandle0) != phandle1:
                return False
        return True

    def _print_diff(self, diff):
        """Prints a single diff to stdout.

        Args:
            diff: The diff to print.
        """
        path = diff.node_path
        diff_type = diff.diff_type
        key = diff.key
        if diff_type == DtbDiffType.PROPERTY_REMOVE:
            print(f"< {path}: {key} = {diff.value0}")
        elif diff_type == DtbDiffType.PROPERTY_MODIFY:
            print(f"< {path}: {key} = {diff.value0}")
            print(f"> {path}: {key} = {diff.value1}")
        elif diff_type == DtbDiffType.PROPERTY_ADD:
            print(f"> {path}: {key} = {diff.value1}")
        elif diff_type == DtbDiffType.SUB_NODE_REMOVE:
            print(f"< {path}")
        elif diff_type == DtbDiffType.SUB_NODE_ADD:
            print(f"> {path}")
        else:
            raise ValueError(f"Unknown diff type {diff_type}")

    @classmethod
    def _handle_diff(cls, handler, diff):
        """Calls a diff handler if it is not None.

        Args:
            handler: The diff handler to call.
            diff: The diff to pass to the handler.
        """
        if handler:
            handler(diff)

    def _traverse(self, offset0, offset1, path, diff_handler=None):
        """Traverses the device tree and finds differences.

        Args:
            offset0: The offset of the current node in the first DTB.
            offset1: The offset of the current node in the second DTB.
            path: The path to the current node.
            diff_handler: A function to call for each diff found.
        """
        full_name = "/" + "/".join(path)
        # properties
        properties0 = self.dtb0.get_node_properties(offset0)
        properties1 = self.dtb1.get_node_properties(offset1)
        phandle0 = properties0.get(self.KEY_PHANDLE)
        phandle1 = properties1.get(self.KEY_PHANDLE)
        if phandle0 is not None:
            phandle0 = self._decode_phandle(phandle0)
        if phandle1 is not None:
            phandle1 = self._decode_phandle(phandle1)
        if phandle0 is not None and phandle1 is not None:
            self.phandle_map[phandle0] = phandle1
        if self.ignore_phandle_diff:
            for properties in (properties0, properties1):
                if self.KEY_PHANDLE in properties:
                    properties.pop(self.KEY_PHANDLE)
        for prop, value0 in sorted(properties0.items()):
            value1 = properties1.get(prop)
            if value1 is None:
                self._handle_diff(
                    diff_handler,
                    DtbDiff(
                        full_name,
                        DtbDiffType.PROPERTY_REMOVE,
                        prop,
                        value0=value0,
                    ),
                )
            else:
                if not self._is_property_same(value0, value1):
                    self._handle_diff(
                        diff_handler,
                        DtbDiff(
                            full_name,
                            DtbDiffType.PROPERTY_MODIFY,
                            prop,
                            value0=value0,
                            value1=value1,
                        ),
                    )
                properties1.pop(prop)
        for prop, value1 in sorted(properties1.items()):
            self._handle_diff(
                diff_handler,
                DtbDiff(
                    full_name, DtbDiffType.PROPERTY_ADD, prop, value1=value1
                ),
            )
        # sub-nodes
        name_offsets0 = self.dtb0.get_subnode_name_offsets(offset0)
        name_offsets1 = self.dtb1.get_subnode_name_offsets(offset1)
        if self.ignore_aliases and self.KEY_ALIASES in name_offsets1:
            name_offsets1.pop(self.KEY_ALIASES)
        if self.ignore_symbols and self.KEY_SYMBOLS in name_offsets1:
            name_offsets1.pop(self.KEY_SYMBOLS)
        for name, sub_offset0 in sorted(name_offsets0.items()):
            if self.ignore_aliases and name == self.KEY_ALIASES:
                continue
            if self.ignore_symbols and name == self.KEY_SYMBOLS:
                continue
            sub_offset1 = name_offsets1.get(name)
            path.append(name)
            full_name = "/" + "/".join(path)
            if sub_offset1 is None:
                self._handle_diff(
                    diff_handler,
                    DtbDiff(full_name, DtbDiffType.SUB_NODE_REMOVE, prop),
                )
            else:
                self._traverse(
                    sub_offset0, sub_offset1, path, diff_handler=diff_handler
                )
                name_offsets1.pop(name)
            path.pop()
        for name in sorted(name_offsets1):
            full_name = "/" + "/".join((*path, name))
            self._handle_diff(
                diff_handler,
                DtbDiff(full_name, DtbDiffType.SUB_NODE_ADD, prop),
            )

    def check(self, dtb0, dtb1):
        """Checks the diff between two DTBs.

        Args:
            dtb0: The first DTB as a byte string.
            dtb1: The second DTB as a byte string.
        """
        self.dtb0 = Dtb(dtb0)
        self.dtb1 = Dtb(dtb1)
        self.phandle_map = {}
        # 1st pass: Initialize phandle_map
        self._traverse(0, 0, [])
        # 2nd pass: Use phandle_map and print diff
        self._traverse(0, 0, [], diff_handler=self._print_diff)


def read_dtb(path):
    """Reads a DTB from a file.

    Args:
        path: The path to the DTB file.

    Returns:
        The DTB as a byte string.
    """
    with open(path, "rb") as f:
        return f.read()


def main(dtb_file0, dtb_file1):
    """Checks the diff between two DTB files.

    Args:
        dtb_file0: The path to the first DTB file.
        dtb_file1: The path to the second DTB file.
    """
    dtb0 = read_dtb(dtb_file0)
    dtb1 = read_dtb(dtb_file1)
    checker = DtbDiffChecker()
    checker.check(dtb0, dtb1)


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:]))
