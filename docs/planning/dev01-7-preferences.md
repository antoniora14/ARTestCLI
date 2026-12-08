# DEV-01.7 · Historical preference loss

**Separate owner decision requested · 2026-12-07 · No recovery claimed**

This record separates the past loss from current preservation and from the
[DEV-01.7 acceptance decision](dev01-7-closure.md). It grants no permission to
modify a profile or remove any installation.

## Facts and limits

An intermediate installer test harness used `New-Item -Force` on the existing
`HKCU\Software\ARTest\ARTestDev` key while creating a marker. The key was
emptied and the final digest check failed. The harness caused the loss. The MSI
did not perform this operation. The project files and separate integration
profile store were not targeted. The original values were not backed up and
could not be recovered from their digest. Never recreate them by assumption.

Preserve `artifacts/acceptance/dev017/preferences-incident.md` and the failed
`installer-final` attempt. Its early results file cannot prove success. The
later read-only repetition only covers its own interval. The 010 guard refused
maintenance on 008 and recorded an absent key before and after on the test
account. This does not prove preservation of populated settings.

## Decision history and options

The owner previously selected a documented exception with mandatory preservation
of current state on 2026-12-07. The subsequent roadmap review asks for a separate
explicit disposition. Keep that prior answer on record. Pending this review,
do not use it or roadmap approval to clear the incident for final sign-off.

| Owner choice | Effect on DEV-01.7 |
| --- | --- |
| A · Confirm the limited historical exception (recommended) | Record the unrecovered loss as an exception only. Keep the failed evidence. This removes only the historical decision blocker. |
| B · Keep the incident blocking | Continue independent technical verification. Withhold acceptance until the owner records a different disposition or authentic recovery evidence is reviewed. |

Both choices require read-only comparisons on known settings in a disposable
profile, preservation of current data and projects, and disclosure of any new
loss. Any new loss blocks acceptance. Neither choice means the historical check
passed, that data was restored, or that the candidate is accepted.

**Current separate disposition:** pending. Record the owner's selection, date
and scope here after the decision. Do not alter earlier incident evidence.
