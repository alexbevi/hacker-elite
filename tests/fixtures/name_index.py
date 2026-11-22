# SPDX-License-Identifier: GPL-3.0-or-later
"""Index traversal and resolved computer pools for small fixture worlds."""


def preorder(rows, key='name'):
    if not rows:
        return []
    first, *rest = rows
    left = [row for row in rest if row[key] <= first[key]]
    right = [row for row in rest if row[key] > first[key]]
    return [first] + preorder(left, key) + preorder(right, key)


def computer_pool(computers, hosts, mask):
    first = {}
    for computer in computers:
        first.setdefault(computer['name'], computer)
    targetable = {host['address'] for host in hosts if host['targetable']}
    resolved = (first[row['name']] for row in preorder(computers))
    return [row for row in resolved if row['security']['type'] & mask and row['running'] and
            row['address'] in targetable and row['company'] != 'Government']
