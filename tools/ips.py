"""Shared IPS output for local Studio edits and rebuilt GCL projects."""


def ips_patch(original, modified):
    """IPS literal records, including the reserved EOF-offset edge case."""
    if len(original) != len(modified) or len(modified) > 0x1000000:
        raise ValueError('IPS export requires equal-size images up to 16 MiB')
    patch, i, block_end = bytearray(b'PATCH'), 0, 0
    while i < len(modified):
        # A small change in a 16 MiB cartridge can leave thousands of
        # pages untouched. Skip whole clean spans in native byte compares.
        # Inside a dirty block keep the same record boundaries as before.
        if i >= block_end:
            block_end = min(i + 4096, len(modified))
            if original[i:block_end] == modified[i:block_end]:
                i = block_end
                continue
        if original[i] == modified[i]:
            i += 1
            continue
        start = i - 1 if i == 0x454F46 else i
        i += 1
        while i < len(modified) and original[i] != modified[i] and i - start < 65535:
            i += 1
        chunk = modified[start:i]
        patch += start.to_bytes(3, 'big') + len(chunk).to_bytes(2, 'big') + chunk
    return bytes(patch + b'EOF')


def apply_ips(original, patch):
    """Apply ordinary IPS to a fixed-size cartridge, including RLE records.

    Reject extension, truncation and trailing garbage. An optional three-byte
    post-EOF length is valid only if it leaves the cartridge size unchanged.
    """
    if not patch.startswith(b'PATCH'):
        raise ValueError('Not an IPS patch')
    at = 5

    def take(size):
        nonlocal at
        if at + size > len(patch):
            raise ValueError('Truncated IPS record')
        data = patch[at:at + size]
        at += size
        return data

    out = bytearray(original)
    while True:
        head = take(3)
        if head == b'EOF':
            if at != len(patch):
                if len(patch) - at != 3 or int.from_bytes(take(3), 'big') != len(original):
                    raise ValueError('Unexpected IPS trailer or image size')
            return bytes(out)
        start = int.from_bytes(head, 'big')
        length = int.from_bytes(take(2), 'big')
        if length:
            data = take(length)
        else:
            length = int.from_bytes(take(2), 'big')
            if not length:
                raise ValueError('Empty IPS run')
            data = take(1) * length
        if start + length > len(out):
            raise ValueError(f'IPS write outside the cartridge at {start:#x}')
        out[start:start + length] = data
