# Agent instructions

## Vienna Android 13 kernel port

When working on Vienna device support, use `VIENNALTE_PORT_PROGRESS.md` as the
live source of truth for remaining work. At the start of each task, read the
whole file, including the bring-up checklist, peripheral backlog, and
not-yet-ported or verified sections. Choose one actionable unchecked item and
work on that item only. Do not repeat completed work or rely on a fixed list
from an earlier prompt. Update the progress file after implementation so a
future task can continue with the next actionable unchecked item.

Use the ACK 5.15 kernel as the base and the repository's `lineage-18.1` branch
as the hardware and legacy-driver reference. Port working driver and board
support, not audit-only notes. Before changing code, inspect the relevant ACK
driver and bindings alongside the legacy implementation. Do not copy obsolete
APIs or enable device-tree nodes based on guesses. If the required protocol,
power sequence, or hardware mapping cannot be established, leave the feature
disabled, document the blocker, and move to another actionable item.

For each completed item, run the smallest relevant validation and build the
Vienna ARM kernel and DTBs when practical. Keep the progress file accurate
about what is implemented, build-validated, and verified on physical hardware.
Never mark hardware-only or Android userspace checks complete without actual
test evidence. Make a separate descriptive commit for each coherent completed
item and push it to `android13-5.15-viennalte` when repository access allows.
Use a concise imperative commit subject in `<subsystem>: <change>` form, such
as `nfc: add Vienna PN547 character-device support`. Keep each commit focused
on one coherent item, explain any important rationale in the body, and include
the required Copilot co-author trailer.

At the end of each task, report the item addressed, commit, validation
performed, and remaining blockers. If no safe code task remains, say so and
identify the unchecked work that requires physical-device testing.
