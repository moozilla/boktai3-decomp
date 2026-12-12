"""IPS for local edits whose compiled procedures keep their original layout."""
from . import project


def rebuild(edits, *, rom=None):
    """Compile at the original addresses and return the modified ROM.

    Reject changes in size or local count, even if the normal overlay linker
    could accommodate them. This keeps the procedure directory untouched and
    prevents stale trailing bytes after a shortened procedure. Use on U33J
    with an original GCL bank. Unrelated modifications are preserved.
    """
    original = project._bank().rom if rom is None else rom
    modified, report = project.rebuild(edits, rom=original, layout="overlay")
    for row in report["changes"]:
        project._check(row["size"] == row["oldSize"] and row["address"] == row["oldAddress"],
                       f"proc {row['id']} changes its size or location")
    project._check(all(project.CODE <= span["start"] < span["end"] <= project.END
                       for span in report["ranges"]), "changes a directory entry or local count")
    return modified


def ips(edits, *, rom=None):
    """Return an IPS containing only the changed bytes of these procedures."""
    from tools.studio.forge import ips_patch

    original = project._bank().rom if rom is None else rom
    return ips_patch(original, rebuild(edits, rom=original))
