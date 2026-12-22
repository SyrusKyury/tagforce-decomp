"""Atomic replacement of the active catalog (W04-J). Stdlib only, Python 3.11+, POSIX and Windows.

The active catalog is one file, `catalog.json`, inside a store directory. A new catalog is published like this:
  1. write the full text to a temporary file in the SAME directory (so the final rename cannot cross a file system),
  2. flush and fsync it,
  3. read it back and validate it (frame, digest, caller's validator),
  4. only then os.replace() it over the active file (atomic on POSIX and on Windows),
  5. fsync the directory where the platform allows it.
Anything that goes wrong before step 4 leaves the active file untouched; an interrupted run leaves at most a stray
temporary file, which the next publish or load removes. A reader therefore sees the old catalog or the new one, never a mix.
Every file carries a frame: {"format": 1, "sha256": <digest of the body text>, "body": <the catalog table>}; a file that
fails its digest is not a catalog. `load` returns the active catalog only if it verifies, otherwise the previous good copy
`catalog.prev.json`, which publish keeps by hard-linking or copying the old active file just before replacing it.
"""
import hashlib
import json
import os
from pathlib import Path

ACTIVE = "catalog.json"
PREVIOUS = "catalog.prev.json"
TEMP_PREFIX = "catalog.tmp."
FORMAT = 1


class PublishError(Exception):
    """The catalog was not published; the active catalog is unchanged."""


def _body_text(body):
    return json.dumps(body, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def encode(body):
    """The complete file text for a catalog table."""
    text = _body_text(body)
    frame = {"format": FORMAT, "sha256": hashlib.sha256(text.encode("utf-8")).hexdigest(), "body": body}
    return json.dumps(frame, sort_keys=True, separators=(",", ":"), ensure_ascii=False) + "\n"


def decode(text):
    """Return (body, problem). The digest is recomputed from the body, so a changed byte is detected."""
    try:
        frame = json.loads(text)
    except (ValueError, RecursionError):
        return None, "not valid JSON"
    if not isinstance(frame, dict) or set(frame) != {"format", "sha256", "body"}:
        return None, "unexpected frame"
    if frame["format"] != FORMAT:
        return None, f"unsupported format {frame['format']!r}"
    if hashlib.sha256(_body_text(frame["body"]).encode("utf-8")).hexdigest() != frame["sha256"]:
        return None, "digest mismatch"
    return frame["body"], None


def _read(path):
    try:
        return decode(Path(path).read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError) as e:
        return None, f"cannot read: {type(e).__name__}"


def clean_stray_temporaries(store):
    """Remove temporary files left by an interrupted publish. Returns how many were removed."""
    n = 0
    for p in Path(store).glob(TEMP_PREFIX + "*"):
        try:
            p.unlink()
            n += 1
        except OSError:
            pass
    return n


def _fsync_dir(store):
    try:
        fd = os.open(store, os.O_RDONLY)
    except OSError:
        return
    try:
        os.fsync(fd)
    except OSError:
        pass
    finally:
        os.close(fd)


def publish(store, body, validator=None, fault=None):
    """Publish `body` as the active catalog. `validator(body)` returns a list of problems (empty = ok).
    `fault(stage)` is a test hook called at 'written', 'validated' and 'replaced'; it may raise to simulate a crash.
    Raises PublishError (active catalog unchanged) when anything fails before the replacement."""
    store = Path(store)
    store.mkdir(parents=True, exist_ok=True)
    clean_stray_temporaries(store)
    text = encode(body)
    tmp = store / f"{TEMP_PREFIX}{os.getpid()}"
    try:
        with open(tmp, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
            fh.flush()
            os.fsync(fh.fileno())
        if fault:
            fault("written")
        back, problem = _read(tmp)
        if problem:
            raise PublishError(f"read-back failed: {problem}")
        if back != body:
            raise PublishError("read-back differs from what was written")
        if validator is not None:
            problems = validator(back)
            if problems:
                raise PublishError("validation failed: " + "; ".join(problems))
        if fault:
            fault("validated")
        active = store / ACTIVE
        if active.exists():
            good, _ = _read(active)
            if good is not None:
                prev_tmp = store / f"{TEMP_PREFIX}prev.{os.getpid()}"
                prev_tmp.write_text(active.read_text(encoding="utf-8"), encoding="utf-8", newline="\n")
                os.replace(prev_tmp, store / PREVIOUS)
        os.replace(tmp, active)
        _fsync_dir(store)
        if fault:
            fault("replaced")
    except PublishError:
        _discard(tmp)
        raise
    except BaseException as e:
        if fault is not None and getattr(e, "simulated_crash", False):
            raise                      # a simulated crash leaves its debris on purpose
        _discard(tmp)
        raise PublishError(f"{type(e).__name__}: {e}") from e


def _discard(path):
    try:
        Path(path).unlink()
    except OSError:
        pass


def load(store):
    """Return (body, source) where source is 'active', 'previous' or None when no valid catalog exists."""
    store = Path(store)
    clean_stray_temporaries(store)
    for name, label in ((ACTIVE, "active"), (PREVIOUS, "previous")):
        p = store / name
        if p.exists():
            body, problem = _read(p)
            if problem is None:
                return body, label
    return None, None
