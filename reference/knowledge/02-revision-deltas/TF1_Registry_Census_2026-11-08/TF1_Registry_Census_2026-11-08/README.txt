TF1Effects — supplemental native table census, 2026-11-08

This archive contains ONLY a read-only auditing tool, current source-derived
census JSON and explanatory report. No game binaries, ISO or PSP plugin.

To check the current source-derived 12 tables, run in the TF1Effects project:
python3 /path/to/TF1_Registry_Census_Audit.py --csv research/registration_records_tf1_eu.csv --json-out registry_census.json

To additionally audit the exact original European libduel_eng.prx ELF:
python3 /path/to/TF1_Registry_Census_Audit.py --csv research/registration_records_tf1_eu.csv --module /path/to/gmodule/libduel_eng.prx --json-out registry_deep_scan.json

This second mode verifies SHA256 and all table rows and scans for new suspect
registration arrays. Candidates are NOT proof of a trigger. The scan cannot
certify exhaustiveness for EBOOT/other PRXs or non-card-keyed event dispatch.
