"""Classify comparison findings (CLASSES.md). Pure functions, stdlib only, Python 3.11+."""

MATCH = "match"
UNVISITED = "unvisited-path"
UNSUPPORTED = "unsupported-mechanic"
FAULT = "execution-fault"
DIVERGENCE = "confirmed-divergence"
CLASSES = (MATCH, UNVISITED, UNSUPPORTED, FAULT, DIVERGENCE)
PRECEDENCE = (FAULT, UNSUPPORTED, UNVISITED, DIVERGENCE, MATCH)

FAILED = {FAULT, DIVERGENCE}
CAN_SUPPORT_CLAIM = {MATCH}

REQUIRED = ("reference_reached", "candidate_reached", "fields_compared", "difference")
OPTIONAL = ("unsupported_mechanic", "fault", "path")


class FindingError(ValueError):
    """The finding is malformed."""


def check_finding(finding):
    """Validate the evidence of one finding and return it. Unknown keys are errors."""
    if not isinstance(finding, dict):
        raise FindingError("finding must be a table")
    for key in finding:
        if key not in REQUIRED + OPTIONAL:
            raise FindingError(f"unknown field {key!r}")
    for key in REQUIRED:
        if key not in finding:
            raise FindingError(f"missing field {key!r}")
    for key in ("reference_reached", "candidate_reached", "difference"):
        if not isinstance(finding[key], bool):
            raise FindingError(f"{key} must be true or false")
    n = finding["fields_compared"]
    if not isinstance(n, int) or isinstance(n, bool) or n < 0:
        raise FindingError("fields_compared must be a non-negative integer")
    for key in ("unsupported_mechanic", "fault", "path"):
        if key in finding and not (isinstance(finding[key], str) and finding[key]):
            raise FindingError(f"{key} must be a non-empty text when given")
    return finding


def classify(finding):
    """Return {"class": ..., "reason": ...} for one finding."""
    f = check_finding(finding)
    if f.get("fault"):
        return {"class": FAULT, "reason": f"candidate stopped with {f['fault']}"}
    if f.get("unsupported_mechanic"):
        return {"class": UNSUPPORTED, "reason": f"candidate does not implement {f['unsupported_mechanic']}"}
    if not f["reference_reached"]:
        return {"class": UNVISITED, "reason": "the reference never reached this path"}
    if not f["candidate_reached"]:
        return {"class": UNVISITED, "reason": "the candidate did not reach what the reference reached"}
    if f["difference"]:
        return {"class": DIVERGENCE, "reason": "both reached the point and a first difference exists"}
    if f["fields_compared"] == 0:
        return {"class": UNVISITED, "reason": "no field was compared, so nothing was proven"}
    return {"class": MATCH, "reason": f"{f['fields_compared']} fields compared, no difference"}


def summarize(findings):
    """Counts by class and the verdict of the whole run: compatible, incompatible, incomplete or inconclusive."""
    counts = {c: 0 for c in CLASSES}
    for f in findings:
        counts[classify(f)["class"]] += 1
    total = sum(counts.values())
    if total == 0:
        verdict = "inconclusive"
    elif counts[FAULT] or counts[DIVERGENCE]:
        verdict = "incompatible"
    elif counts[UNVISITED] or counts[UNSUPPORTED]:
        verdict = "incomplete"
    else:
        verdict = "compatible"
    return {"total": total, "counts": counts, "verdict": verdict}


def claims_compatibility(klass):
    """Only a match may be used as evidence of compatibility."""
    return klass in CAN_SUPPORT_CLAIM


def is_candidate_failure(klass):
    return klass in FAILED
