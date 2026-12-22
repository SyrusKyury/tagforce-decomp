"""Reference implementation of the canonical state hash (HASH.md). Stdlib only."""
import hashlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent / "values"))
import canonical  # noqa: E402

DOMAIN = b"tf1-state-hash-v1"


def state_text(state):
    """Canonical text of a state table; raises canonical.CanonicalError for a value that cannot be written."""
    if not isinstance(state, dict):
        raise canonical.CanonicalError("a state must be a table")
    return canonical.dumps(state)


def state_hash(state):
    """64 lowercase hex characters."""
    return hashlib.sha256(DOMAIN + b"\n" + state_text(state).encode("utf-8")).hexdigest()
